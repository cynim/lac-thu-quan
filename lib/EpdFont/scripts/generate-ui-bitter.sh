#!/bin/bash
# Interface faces of the Lac Thu Quan build: Bitter (static cuts of the variable
# font, with the word space widened to 0.29 em so words stay apart at 8-12 pt), with Inter, Plex Hebrew and
# Noto Arabic behind it for the characters Bitter does not have.
set -e
cd "$(dirname "$0")"
SRC=../builtinFonts/source
IV=()
for r in 0x05D0,0x05EA 0x018F,0x018F 0x0259,0x0259 0x060C,0x060C 0x061B,0x061B 0x061F,0x061F 0x0621,0x0621 0x0640,0x0640 \
  0x064B,0x064B 0x0650,0x0650 0x0654,0x0654 0x0660,0x0669 0x066A,0x066A 0x06BA,0x06BA 0x06D4,0x06D4 0x06D5,0x06D5 \
  0x06F0,0x06F9 0xFB56,0xFB59 0xFB66,0xFB69 0xFB7A,0xFB7D 0xFB88,0xFB95 0xFB9E,0xFB9F 0xFBA6,0xFBB1 0xFBFC,0xFBFF \
  0xFE80,0xFEFC; do IV+=(--additional-intervals "$r"); done
gen() { # name size weight style inter-weight options...
  local n=$1 z=$2 w=$3 s=$4 i=$5; shift 5
  python3 fontconvert.py "$n" "$z" $SRC/Bitter/Bitter-UI-$w.ttf $SRC/Inter/Inter-UI-$i.ttf \
    $SRC/IBMPlexSansHebrew/IBMPlexSansHebrew-$s.ttf $SRC/NotoSansArabic/NotoSansArabic-$s.ttf \
    "${IV[@]}" "$@" > ../builtinFonts/$n.h
  echo "$n"
}
# 1-bit faces: Xteink readers
gen bitter_ui_8_regular 8 600 Regular 650 --force-autohint --mono-cutoff 6 --mono-primary
gen bitter_ui_10_regular 10 600 Regular 650 --force-autohint --mono-cutoff 6 --mono-primary
gen bitter_ui_10_bold 10 800 Bold 800 --force-autohint --mono-cutoff 6 --mono-primary
gen bitter_ui_12_regular 12 500 Regular 500 --force-autohint --mono-cutoff 6
gen bitter_ui_12_bold 12 800 Bold 800 --force-autohint --mono-cutoff 6
# 2-bit faces scaled 1.2x at run time: Xteink X4 Pro
gen bitter_ui_8_regular_2bit 8 600 Regular 650 --2bit
gen bitter_ui_10_regular_2bit 10 500 Regular 500 --2bit
gen bitter_ui_10_bold_2bit 10 800 Bold 800 --2bit
gen bitter_ui_12_bold_2bit 12 800 Bold 800 --2bit
# 2-bit faces at the drawn sizes: Metalio E-Ink 4 Plus (12 regular also serves the X4 Pro)
gen bitter_ui_12_regular_2bit 12 500 Regular 500 --2bit
gen bitter_ui_15_regular_2bit 15 500 Regular 500 --2bit
gen bitter_ui_15_bold_2bit 15 800 Bold 800 --2bit
gen bitter_ui_18_regular_2bit 18 500 Regular 500 --2bit
gen bitter_ui_18_bold_2bit 18 800 Bold 800 --2bit
# Digits of the device dashboard: the clock (24 pt) and the lunar days (6 pt),
# and the same at the 1.5x drawn size.
digits() {
  local n=$1 z=$2 w=$3; shift 3
  python3 fontconvert.py "$n" "$z" $SRC/Bitter/Bitter-UI-$w.ttf --no-default-intervals \
    --additional-intervals 0x002D,0x003A "$@" > ../builtinFonts/$n.h
  echo "$n"
}
digits bitter_ui_clock_24 24 800 --force-autohint --mono-cutoff 6
digits bitter_ui_lunar_6 6 600 --force-autohint --mono-cutoff 6 --mono-primary
digits bitter_ui_clock_36_2bit 36 800 --2bit
digits bitter_ui_lunar_9_2bit 9 600 --2bit
# The large clock of the calendar home and the day of the cover-wall lock screen.
digits bitter_ui_clock_52 52 800 --force-autohint --mono-cutoff 6
digits bitter_ui_clock_60_2bit 60 800 --2bit
