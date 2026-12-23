#!/bin/bash
# Mở app Máy Bắn Bóng như một cửa sổ riêng
DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
URL="file://$DIR/MayBanBong_App.html"
for b in google-chrome chromium chromium-browser microsoft-edge brave-browser; do
  if command -v "$b" &> /dev/null; then "$b" --app="$URL" --window-size=1280,860 & exit 0; fi
done
xdg-open "$URL" &
