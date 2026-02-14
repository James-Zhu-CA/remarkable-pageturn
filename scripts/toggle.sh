#!/bin/sh
# Smart toggle script for rm-pageturn
# Checks if a PDF is open before starting

PAGETURN_BIN="/home/root/rm-pageturn"

# Check if rm-pageturn is already running
if pgrep -x "rm-pageturn" > /dev/null; then
    echo "rm-pageturn is already running (PID: $(pgrep -x rm-pageturn))"
    echo "Use three-finger tap to toggle ON/OFF, or Ctrl+C/killall to exit"
    exit 0
fi

# Check if xochitl PDF renderer is running (indicates PDF is open)
if pgrep -f "xochitl_pdf_renderer" > /dev/null; then
    echo "PDF detected! Starting rm-pageturn..."
    echo "Three-finger tap toggles ON/OFF. Ctrl+C exits process."
    exec "$PAGETURN_BIN"
else
    # Allow force start with --force flag
    if [ "$1" = "--force" ]; then
        echo "Force mode: Starting rm-pageturn..."
        echo "WARNING: This will intercept ALL touch input!"
        echo "Three-finger tap toggles ON/OFF. Ctrl+C exits process."
        exec "$PAGETURN_BIN"
    else
        echo "No PDF currently open."
        echo "Please open a PDF document first, then run this script again."
        echo ""
        echo "To force start anyway, use: $0 --force"
        exit 1
    fi
fi
