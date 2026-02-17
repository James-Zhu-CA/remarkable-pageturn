# rm-pageturn v2.2

**[English]** / [中文](#chinese)

A lightweight utility for reMarkable Paper Pro that enables "Tap to Turn Page" functionality by intercepting touch events and simulating swipe gestures.

## ✨ Features (v2.2)
- ✅ Detects quick taps on the screen and injects left-swipe gesture (Next Page)
- ✅ **Three-finger toggle gesture** - tap with three fingers to toggle page-turn ON/OFF
- ✅ **Smart toggle script** - only starts when PDF is open
- ✅ **Auto-start service** - starts automatically after reboot
- ✅ **Safe boot default** - page-turn is OFF after startup, enable via three-finger tap
- ✅ Fixed event passthrough - swipes, pinches, and pen input work normally
- ✅ Multi-touch detection - won't interfere with zoom/gestures
- ✅ Zero-dependency static binary (cross-compiled via Zig)

## 🚀 Installation

Tip: For easier setup and troubleshooting, using an AI coding assistant is recommended:
- Cursor
- Trae
- Antigravity

1. Connect your reMarkable via USB or ensure SSH access.
2. Run the deployment script:
   ```bash
   chmod +x scripts/deploy.sh
   export RM_HOST=root@10.11.99.1
   ./scripts/deploy.sh
   ```
   This installs/updates a persistent `systemd` service (`/usr/lib/systemd/system/rm-pageturn.service`) and enables auto-start.
3. Authentication options (choose one):
   - SSH key (recommended): leave password prompt empty.
   - Password via env var:
     ```bash
     export RM_SSH_PASS='YOUR_DEVICE_ROOT_PASSWORD'
     ./scripts/deploy.sh
     ```
   - Password prompt: run `./scripts/deploy.sh`, then input your own device password.

## 📖 Usage

### Recommended: Smart Toggle (with PDF Detection)

SSH into your device:
```bash
ssh root@10.11.99.1
```

**Start with PDF detection:**
```bash
./toggle.sh
# Only starts if a PDF is currently open
```

**Force start (bypass check):**
```bash
./toggle.sh --force
# WARNING: Will intercept ALL touch input!
```

### Manual Start

```bash
ssh root@10.11.99.1
./rm-pageturn
```

### Service Management

```bash
ssh root@10.11.99.1 'systemctl status rm-pageturn --no-pager'
```

```bash
ssh root@10.11.99.1 'systemctl restart rm-pageturn'
```

### 🛑 Control Methods

1. **Three-finger tap** - Toggle page-turn ON/OFF (within 500ms)
2. **Ctrl+C** - Exit the process in SSH terminal

## ⚙️ Configuration

You can adjust sensitivity by editing `src/main.c` and redeploying:

- `TAP_THRESHOLD_PX` (default: 50) - Maximum movement for tap detection
- `TAP_DURATION_MS` (default: 300) - Maximum duration for tap
- `SWIPE_DISTANCE` (default: 600) - Distance of injected swipe

## ⚠️ Troubleshooting

**Touch behavior not expected?**
- Use three-finger tap to toggle page-turn OFF first
- Or press Ctrl+C in SSH terminal
- If unresponsive: `ssh root@10.11.99.1 "killall rm-pageturn"`

**Too sensitive / not sensitive enough?**
- Adjust `TAP_THRESHOLD_PX` and `TAP_DURATION_MS` in `src/main.c`
- Run `./scripts/deploy.sh` to redeploy

**Toggle script says "No PDF open" but I have one?**
- Try `./toggle.sh --force`
- Or use `./rm-pageturn` directly

**Lost after reboot / service not found?**
- Re-run deployment: `./scripts/deploy.sh`
- Verify service file and boot link:
  - `ssh root@10.11.99.1 'ls -l /usr/lib/systemd/system/rm-pageturn.service'`
  - `ssh root@10.11.99.1 'ls -l /usr/lib/systemd/system/multi-user.target.wants/rm-pageturn.service'`
- Check status:
  - `ssh root@10.11.99.1 'systemctl status rm-pageturn --no-pager'`

---

<a name="chinese"></a>
# rm-pageturn v2.2 (中文说明)

专为 reMarkable Paper Pro 设计的轻量级工具,通过拦截屏幕点击事件并模拟滑动操作,实现"点击翻页"功能。

## ✨ 功能特性 (v2.2)
- ✅ 检测屏幕快速点击,自动注入左滑手势(下一页)
- ✅ **三指开关手势** - 三指同时点击屏幕可开/关翻页功能
- ✅ **智能启动脚本** - 仅在打开PDF时启动拦截
- ✅ **开机自启服务** - 重启后自动启动
- ✅ **安全默认状态** - 启动后默认关闭翻页，三指点击再开启
- ✅ 修复事件透传Bug - 滑动、缩放、电磁笔输入正常工作
- ✅ 多指操作检测 - 不会干扰缩放等手势
- ✅ 零依赖静态二进制文件(使用 Zig 交叉编译)

## 🚀 安装步骤

建议：为了更顺利地安装和排障，优先使用以下 AI 开发工具之一：
- Cursor
- Trae
- Antigravity

1. 通过 USB 连接 reMarkable 或确保 SSH 可用。
2. 运行部署脚本:
   ```bash
   chmod +x scripts/deploy.sh
   export RM_HOST=root@10.11.99.1
   ./scripts/deploy.sh
   ```
   脚本会安装/更新持久化 `systemd` 服务（`/usr/lib/systemd/system/rm-pageturn.service`）并启用开机自启动。
3. 认证方式（任选其一）：
   - SSH key（推荐）：密码提示时直接回车。
   - 环境变量传入密码：
     ```bash
     export RM_SSH_PASS='你的设备 root 密码'
     ./scripts/deploy.sh
     ```
   - 交互输入：直接运行 `./scripts/deploy.sh`，按提示输入你自己的设备密码。

## 📖 使用方法

### 推荐: 智能启动 (带 PDF 检测)

SSH 连接到设备:
```bash
ssh root@10.11.99.1
```

**智能启动 (仅PDF打开时):**
```bash
./toggle.sh
# 仅在当前有PDF打开时启动
```

**强制启动 (跳过检查):**
```bash
./toggle.sh --force
# 警告: 会拦截所有触摸输入!
```

### 手动启动

```bash
ssh root@10.11.99.1
./rm-pageturn
```

### 服务管理

```bash
ssh root@10.11.99.1 'systemctl status rm-pageturn --no-pager'
```

```bash
ssh root@10.11.99.1 'systemctl restart rm-pageturn'
```

### 🛑 控制方式

1. **三指点击** - 500毫秒内三指点击可切换翻页功能开/关
2. **Ctrl+C** - 在SSH终端按 Ctrl+C 退出进程

## ⚙️ 配置

可以通过编辑 `src/main.c` 并重新部署来调整灵敏度:

- `TAP_THRESHOLD_PX` (默认: 50) - 点击检测的最大移动距离
- `TAP_DURATION_MS` (默认: 300) - 点击检测的最大时长
- `SWIPE_DISTANCE` (默认: 600) - 注入滑动的距离

## ⚠️ 故障排除

**运行时触摸行为异常?**
- 先用三指点击关闭翻页功能
- 或在SSH终端按 Ctrl+C
- 如果无响应: `ssh root@10.11.99.1 "killall rm-pageturn"`

**太灵敏 / 不够灵敏?**
- 调整 `src/main.c` 中的 `TAP_THRESHOLD_PX` 和 `TAP_DURATION_MS`
- 运行 `./scripts/deploy.sh` 重新部署

**启动脚本提示"未打开PDF"但实际已打开?**
- 尝试 `./toggle.sh --force`
- 或直接使用 `./rm-pageturn`

**重启后功能丢失 / 服务找不到?**
- 重新执行部署：`./scripts/deploy.sh`
- 检查服务文件与开机链接：
  - `ssh root@10.11.99.1 'ls -l /usr/lib/systemd/system/rm-pageturn.service'`
  - `ssh root@10.11.99.1 'ls -l /usr/lib/systemd/system/multi-user.target.wants/rm-pageturn.service'`
- 查看服务状态：
  - `ssh root@10.11.99.1 'systemctl status rm-pageturn --no-pager'`

## 📝 版本历史

**v2.2** (2026-02-14)
- 新增: systemd 开机自启动
- 改进: 默认启动状态为翻页关闭（OFF）

**v2.1** (2026-02-14)
- 改进: 三指手势改为开关翻页功能（ON/OFF）

**v2.0** (2026-02-14)
- 新增: 三指退出手势
- 新增: 智能启动脚本 (PDF检测)
- 修复: 事件透传逻辑Bug
- 改进: 多指操作检测和透传

**v1.0** (2026-02-14)
- 初始版本: 基础点击转翻页功能
