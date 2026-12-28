#!/bin/bash
set -euo pipefail

SRC=$1
shift
NAME=$(basename "$SRC")
[[ "$NAME" == *.component && "$NAME" != -* ]] || exit 2
DST="$HOME/Library/Audio/Plug-Ins/Components"
SYSTEM_INSTALL=false

for arg in "$@"; do
  case "$arg" in
    --user) DST="$HOME/Library/Audio/Plug-Ins/Components"; SYSTEM_INSTALL=false ;;
    --system) DST="/Library/Audio/Plug-Ins/Components"; SYSTEM_INSTALL=true ;;
    *) echo "usage: $0 [--user|--system]" >&2; exit 2 ;;
  esac
done

install_command() {
  if "$SYSTEM_INSTALL"; then
    sudo "$@"
  else
    "$@"
  fi
}

if [ ! -d "$SRC" ]; then
  echo "Not built: $SRC" >&2
  exit 1
fi

# Use the bundle's actual identity when validating, rather than duplicating it.
PLIST="$SRC/Contents/Info.plist"
TYPE=$(/usr/bin/plutil -extract AudioComponents.0.type raw -o - "$PLIST")
SUBTYPE=$(/usr/bin/plutil -extract AudioComponents.0.subtype raw -o - "$PLIST")
MANUFACTURER=$(/usr/bin/plutil -extract AudioComponents.0.manufacturer raw -o - "$PLIST")

case "$TYPE" in aufx|aumf) ;; *) echo "Unsupported AU type $TYPE" >&2; exit 1 ;; esac
if ! /usr/bin/codesign --verify --deep --strict "$SRC" 2>/dev/null; then
  /usr/bin/codesign --force --sign - --timestamp=none "$SRC"
fi
/usr/bin/codesign --verify --deep --strict "$SRC"

install_command mkdir -p "$DST"
if [ -e "$DST/$NAME" ]; then
  BACKUP=$(mktemp -d "$HOME/Library/Audio/AU-backup.XXXXXXXX")
  /usr/bin/ditto "$DST/$NAME" "$BACKUP/$NAME"
  echo "Previous version saved in $BACKUP"
  install_command rm -rf "$DST/$NAME"
fi
install_command /usr/bin/ditto "$SRC" "$DST/$NAME"
/usr/bin/codesign --verify --deep --strict "$DST/$NAME"
echo "Installed to $DST/$NAME"

# Refresh this user's registrar so auval and newly opened hosts see the bundle.
/usr/bin/killall -u "$(id -un)" AudioComponentRegistrar 2>/dev/null || true
# Discovery is asynchronous, especially on machines with many installed AUs.
VALIDATION_LOG=$(mktemp -t plugin-auval)
trap 'rm -f "$VALIDATION_LOG"' EXIT
for attempt in {1..15}; do
  if /usr/bin/auval -v "$TYPE" "$SUBTYPE" "$MANUFACTURER" > "$VALIDATION_LOG" 2>&1; then
    cat "$VALIDATION_LOG"
    exit 0
  else
    VALIDATION_STATUS=$?
  fi
  # Retry only missing registration, never a plugin validation failure.
  if ! /usr/bin/grep -q "FATAL ERROR: didn't find the component" "$VALIDATION_LOG" \
      || [ "$attempt" -eq 15 ]; then
    cat "$VALIDATION_LOG" >&2
    exit "$VALIDATION_STATUS"
  fi
  sleep 2
done
