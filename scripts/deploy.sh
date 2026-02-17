#!/bin/bash
set -e

HOST="${RM_HOST:-root@10.11.99.1}"
SRC_DIR="$(dirname "$0")/../src"
BIN_NAME="rm-pageturn"
SERVICE_FILE="$(dirname "$0")/rm-pageturn.service"
REMOTE_UNIT_DIR="/usr/lib/systemd/system"
REMOTE_WANTS_DIR="/usr/lib/systemd/system/multi-user.target.wants"
REMOTE_UNIT_FILE="$REMOTE_UNIT_DIR/rm-pageturn.service"
REMOTE_WANTS_LINK="$REMOTE_WANTS_DIR/rm-pageturn.service"
SSH_OPTS="-o StrictHostKeyChecking=accept-new"
USE_SSHPASS=0
PASS=""

if command -v sshpass >/dev/null 2>&1; then
  if [ -n "${RM_SSH_PASS:-}" ]; then
    PASS="$RM_SSH_PASS"
    USE_SSHPASS=1
  else
    read -rsp "Enter SSH password for $HOST (leave empty to use SSH key): " PASS
    echo
    if [ -n "$PASS" ]; then
      USE_SSHPASS=1
    fi
  fi
fi

ssh_cmd() {
  if [ "$USE_SSHPASS" -eq 1 ]; then
    sshpass -p "$PASS" ssh $SSH_OPTS "$HOST" "$@"
  else
    ssh $SSH_OPTS "$HOST" "$@"
  fi
}

scp_cmd() {
  if [ "$USE_SSHPASS" -eq 1 ]; then
    sshpass -p "$PASS" scp $SSH_OPTS "$@"
  else
    scp $SSH_OPTS "$@"
  fi
}

echo "Compiling $BIN_NAME..."
zig cc -target aarch64-linux-musl "$SRC_DIR/main.c" -o "$BIN_NAME"

echo "Stopping existing process..."
ssh_cmd \
  "systemctl stop rm-pageturn.service 2>/dev/null || true; \
   killall rm-pageturn 2>/dev/null || true; \
   pkill -x rm-pageturn 2>/dev/null || true"

echo "Deploying to $HOST..."
scp_cmd "$BIN_NAME" "$HOST:/home/root/"

echo "Setting permissions..."
ssh_cmd "chmod +x /home/root/$BIN_NAME"

echo "Deploying toggle script..."
scp_cmd "$SRC_DIR/../scripts/toggle.sh" "$HOST:/home/root/"
ssh_cmd "chmod +x /home/root/toggle.sh"

echo "Deploying systemd service..."
scp_cmd "$SERVICE_FILE" "$HOST:/home/root/rm-pageturn.service"

echo "Enabling and restarting service..."
ssh_cmd \
  "set -e; \
   mount -o remount,rw /; \
   trap 'mount -o remount,ro /' EXIT; \
   mkdir -p $REMOTE_UNIT_DIR; \
   cp /home/root/rm-pageturn.service $REMOTE_UNIT_FILE; \
   chmod 644 $REMOTE_UNIT_FILE; \
   mkdir -p $REMOTE_WANTS_DIR; \
   ln -sf ../rm-pageturn.service $REMOTE_WANTS_LINK; \
   rm -f /etc/systemd/system/rm-pageturn.service /etc/systemd/system/multi-user.target.wants/rm-pageturn.service; \
   systemctl daemon-reload; \
   systemctl restart rm-pageturn.service; \
   test -f $REMOTE_UNIT_FILE; \
   test -L $REMOTE_WANTS_LINK"

echo "Done! Usage:"
echo "  ssh $HOST 'systemctl status rm-pageturn --no-pager'"
echo "  Three-finger tap toggles page-turn ON/OFF (default after boot: OFF)"
