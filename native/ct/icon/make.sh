#!/bin/bash
# Makes icon.png of icon_phone.png. icon_phone.png is the program's picture and fills its square, as phones cut an icon to
# their own shape; icon.png has the rounded shape and the margin of a computer's icons. To change the icon, put another
# picture of 1024 by 1024 dots in icon_phone.png's place and run this. Needs rsvg-convert (librsvg).
set -euo pipefail
cd "$(dirname "$0")"

{
    printf '<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" viewBox="0 0 1024 1024">'
    printf '<clipPath id="tile"><rect x="100" y="100" width="824" height="824" rx="185"/></clipPath>'
    printf '<image x="100" y="100" width="824" height="824" clip-path="url(#tile)" xlink:href="data:image/png;base64,'
    base64 < icon_phone.png | tr -d '\n'
    printf '"/></svg>'
} | rsvg-convert --unlimited -w 1024 -h 1024 -o icon.png
