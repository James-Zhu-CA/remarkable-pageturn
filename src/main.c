#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define INPUT_DEVICE "/dev/input/event3"
#define TAP_THRESHOLD_PX 50
#define TAP_DURATION_MS 300
#define SWIPE_DISTANCE 600
#define SWIPE_STEPS 10
#define MAX_SLOTS 10

// Event buffer to store events while deciding if it's a tap
#define MAX_BUFFERED_EVENTS 1024

struct input_event event_buffer[MAX_BUFFERED_EVENTS];
int buffer_count = 0;

int input_fd = -1;
int uinput_fd = -1;
int touch_min_x = 0;
int touch_max_x = 1248;
int touch_min_y = 0;
int touch_max_y = 2208;

// Multi-touch tracking for exit gesture
bool active_slots[MAX_SLOTS] = {false};
int active_slot_count = 0;
long three_finger_start_time = 0;

// Exit flag
volatile sig_atomic_t should_exit = 0;
volatile sig_atomic_t toggle_requested = 0;

void signal_handler(int sig) { should_exit = 1; }

void detect_touch_ranges() {
  struct input_absinfo absinfo;

  if (ioctl(input_fd, EVIOCGABS(ABS_MT_POSITION_X), &absinfo) == 0) {
    touch_min_x = absinfo.minimum;
    touch_max_x = absinfo.maximum;
  }

  if (ioctl(input_fd, EVIOCGABS(ABS_MT_POSITION_Y), &absinfo) == 0) {
    touch_min_y = absinfo.minimum;
    touch_max_y = absinfo.maximum;
  }

  if (touch_max_x <= touch_min_x) {
    touch_min_x = 0;
    touch_max_x = 1248;
  }
  if (touch_max_y <= touch_min_y) {
    touch_min_y = 0;
    touch_max_y = 2208;
  }
}

void setup_uinput() {
  struct uinput_user_dev uidev;

  uinput_fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
  if (uinput_fd < 0) {
    perror("error opening uinput");
    exit(EXIT_FAILURE);
  }

  // Enable Touch events
  ioctl(uinput_fd, UI_SET_EVBIT, EV_KEY);
  ioctl(uinput_fd, UI_SET_KEYBIT, BTN_TOUCH);

  ioctl(uinput_fd, UI_SET_EVBIT, EV_ABS);
  ioctl(uinput_fd, UI_SET_ABSBIT, ABS_MT_SLOT);
  ioctl(uinput_fd, UI_SET_ABSBIT, ABS_MT_TOUCH_MAJOR);
  ioctl(uinput_fd, UI_SET_ABSBIT, ABS_MT_POSITION_X);
  ioctl(uinput_fd, UI_SET_ABSBIT, ABS_MT_POSITION_Y);
  ioctl(uinput_fd, UI_SET_ABSBIT, ABS_MT_TRACKING_ID);
  ioctl(uinput_fd, UI_SET_ABSBIT, ABS_MT_PRESSURE);

  // Enable Syn events
  ioctl(uinput_fd, UI_SET_EVBIT, EV_SYN);

  memset(&uidev, 0, sizeof(uidev));
  snprintf(uidev.name, UINPUT_MAX_NAME_SIZE, "rm-pageturn-virtual-touch");
  uidev.id.bustype = BUS_USB;
  uidev.id.vendor = 0x1234;
  uidev.id.product = 0x5678;
  uidev.id.version = 1;

  // Mirror the real touch panel coordinate range.
  uidev.absmin[ABS_MT_SLOT] = 0;
  uidev.absmax[ABS_MT_SLOT] = MAX_SLOTS - 1;
  uidev.absmin[ABS_MT_TOUCH_MAJOR] = 0;
  uidev.absmax[ABS_MT_TOUCH_MAJOR] = 255;
  uidev.absmin[ABS_MT_POSITION_X] = touch_min_x;
  uidev.absmax[ABS_MT_POSITION_X] = touch_max_x;
  uidev.absmin[ABS_MT_POSITION_Y] = touch_min_y;
  uidev.absmax[ABS_MT_POSITION_Y] = touch_max_y;
  uidev.absmin[ABS_MT_TRACKING_ID] = 0;
  uidev.absmax[ABS_MT_TRACKING_ID] = 65535;
  uidev.absmin[ABS_MT_PRESSURE] = 0;
  uidev.absmax[ABS_MT_PRESSURE] = 255;

  write(uinput_fd, &uidev, sizeof(uidev));
  if (ioctl(uinput_fd, UI_DEV_CREATE) < 0) {
    perror("error creating uinput device");
    exit(EXIT_FAILURE);
  }
}

void emit_event(int type, int code, int value) {
  struct input_event ie;
  memset(&ie, 0, sizeof(ie));
  ie.type = type;
  ie.code = code;
  ie.value = value;
  write(uinput_fd, &ie, sizeof(ie));
}

void emit_syn() { emit_event(EV_SYN, SYN_REPORT, 0); }

// Store event in buffer
void buffer_event(struct input_event *ev) {
  if (buffer_count < MAX_BUFFERED_EVENTS) {
    event_buffer[buffer_count++] = *ev;
  }
}

// Flush buffer to uinput
void flush_buffer() {
  for (int i = 0; i < buffer_count; i++) {
    write(uinput_fd, &event_buffer[i], sizeof(struct input_event));
  }
  buffer_count = 0;
}

void inject_swipe_left() {
  // Simulate a swipe from right to left (next page) in real touch coordinates.
  int width = touch_max_x - touch_min_x;
  int height = touch_max_y - touch_min_y;
  int start_x = touch_min_x + (width * 80) / 100;
  int start_y = touch_min_y + (height / 2);
  int min_end_x = touch_min_x + (width * 5) / 100;
  int swipe_distance = SWIPE_DISTANCE;
  int min_distance = width / 3;
  int max_distance = start_x - min_end_x;

  if (swipe_distance < min_distance) {
    swipe_distance = min_distance;
  }
  if (swipe_distance > max_distance) {
    swipe_distance = max_distance;
  }

  // Using tracking ID 1000 to distinguish from real touches
  emit_event(EV_ABS, ABS_MT_SLOT, 0);
  emit_event(EV_ABS, ABS_MT_TRACKING_ID, 1000);
  emit_event(EV_KEY, BTN_TOUCH, 1);
  emit_event(EV_ABS, ABS_MT_POSITION_X, start_x);
  emit_event(EV_ABS, ABS_MT_POSITION_Y, start_y);
  emit_event(EV_ABS, ABS_MT_TOUCH_MAJOR, 16);
  emit_event(EV_ABS, ABS_MT_PRESSURE, 50);
  emit_syn();

  usleep(10000);

  for (int i = 0; i < SWIPE_STEPS; i++) {
    emit_event(EV_ABS, ABS_MT_SLOT, 0);
    int x = start_x - (swipe_distance * (i + 1) / SWIPE_STEPS);
    if (x < min_end_x) {
      x = min_end_x;
    }
    emit_event(EV_ABS, ABS_MT_POSITION_X, x);
    emit_event(EV_ABS, ABS_MT_POSITION_Y, start_y);
    emit_event(EV_ABS, ABS_MT_TOUCH_MAJOR, 16);
    emit_syn();
    usleep(5000);
  }

  emit_event(EV_ABS, ABS_MT_SLOT, 0);
  emit_event(EV_ABS, ABS_MT_TRACKING_ID, -1);
  emit_event(EV_KEY, BTN_TOUCH, 0);
  emit_syn();

  printf("Injected Swipe Left\n");
}

long get_time_ms() {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

// Track slot activation for multi-finger detection
void update_slot_tracking(int slot, bool is_active) {
  if (slot < 0 || slot >= MAX_SLOTS)
    return;

  if (active_slots[slot] != is_active) {
    active_slots[slot] = is_active;
    active_slot_count += is_active ? 1 : -1;

    // Detect three-finger tap
    if (active_slot_count >= 3) {
      if (three_finger_start_time == 0) {
        three_finger_start_time = get_time_ms();
        printf("Three fingers detected...\n");
      }
    } else {
      // Check if it was a quick three-finger tap
      if (three_finger_start_time > 0) {
        long duration = get_time_ms() - three_finger_start_time;
        if (duration < 500) { // Quick tap within 500ms
          printf("TOGGLE: Three-finger tap detected!\n");
          toggle_requested = 1;
        }
        three_finger_start_time = 0;
      }
    }
  }
}

int main() {
  // Setup signal handlers
  signal(SIGINT, signal_handler);
  signal(SIGTERM, signal_handler);

  input_fd = open(INPUT_DEVICE, O_RDONLY);
  if (input_fd < 0) {
    perror("Failed to open input device");
    return 1;
  }

  // GRAB device to intercept
  if (ioctl(input_fd, EVIOCGRAB, 1) < 0) {
    perror("Failed to grab device");
    return 1;
  }

  detect_touch_ranges();
  setup_uinput();
  printf("Listening on %s...\n", INPUT_DEVICE);
  printf("Touch range X:%d-%d Y:%d-%d\n", touch_min_x, touch_max_x, touch_min_y,
         touch_max_y);
  printf("Three-finger tap: toggle page-turn on/off\n");
  printf("Exit process: Ctrl+C\n");

  struct input_event ev;
  int start_x = -1, start_y = -1;
  long start_time = 0;
  bool potential_tap = false;
  bool feature_enabled = false;
  int current_slot = 0;
  printf("Page-turn default state: %s\n",
         feature_enabled ? "ENABLED" : "DISABLED");
  printf("Use three-finger tap to switch state.\n");
  while (!should_exit) {
    if (read(input_fd, &ev, sizeof(ev)) < 0) {
      if (errno == EINTR)
        continue;
      perror("Read error");
      break;
    }

    if (ev.type == EV_ABS) {
      // Track current slot
      if (ev.code == ABS_MT_SLOT) {
        current_slot = ev.value;
      } else if (ev.code == ABS_MT_TRACKING_ID) {
        bool is_active = (ev.value != -1);
        update_slot_tracking(current_slot, is_active);

        // Only consider single-finger taps when feature is enabled.
        if (feature_enabled && active_slot_count == 1 && is_active) {
          // Touch Down (single finger)
          start_time = get_time_ms();
          potential_tap = true;
          buffer_count = 0;
          start_x = -1;
          start_y = -1;
        } else if (active_slot_count == 0 && !is_active) {
          // Touch Up
          if (potential_tap) {
            long duration = get_time_ms() - start_time;
            if (duration < TAP_DURATION_MS) {
              // It's a TAP!
              inject_swipe_left();
              potential_tap = false;
              buffer_count = 0; // Clear buffer
              continue;
            }
            // Touch lasted too long, fall back to normal passthrough.
            potential_tap = false;
          }
        } else {
          // Multi-finger, invalidate tap
          potential_tap = false;
        }
      } else if (ev.code == ABS_MT_POSITION_X && potential_tap) {
        if (start_x == -1)
          start_x = ev.value;
        int d = abs(ev.value - start_x);
        if (d > TAP_THRESHOLD_PX) {
          potential_tap = false;
        }
      } else if (ev.code == ABS_MT_POSITION_Y && potential_tap) {
        if (start_y == -1)
          start_y = ev.value;
        int d = abs(ev.value - start_y);
        if (d > TAP_THRESHOLD_PX) {
          potential_tap = false;
        }
      }
    }

    if (toggle_requested) {
      toggle_requested = 0;
      feature_enabled = !feature_enabled;
      potential_tap = false;
      if (buffer_count > 0) {
        flush_buffer();
      }
      printf("Page-turn is now %s\n",
             feature_enabled ? "ENABLED" : "DISABLED");
    }

    if (potential_tap) {
      // Still might be a tap, buffer it
      buffer_event(&ev);
    } else {
      // Not a tap anymore or multi-finger
      // Flush buffer first if we just transitioned
      if (buffer_count > 0) {
        flush_buffer();
      }
      // Passthrough current event
      write(uinput_fd, &ev, sizeof(ev));
    }
  }

  printf("\nExiting gracefully...\n");

  // Flush any remaining buffered events
  if (buffer_count > 0) {
    flush_buffer();
  }

  ioctl(input_fd, EVIOCGRAB, 0);
  close(input_fd);
  ioctl(uinput_fd, UI_DEV_DESTROY);
  close(uinput_fd);
  return 0;
}
