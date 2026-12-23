#!/usr/bin/env bash

# FILE: 'fixpaths.sh'
# VERSION: '0.0.1'
# FILE_DATE: 'Mon Dec 14 02:27:57 AM CST 2026'
# INFO: convert back slashes to forward slashes and remove prefix 

file="$1"
prefix="$2"

if [[ -z "$file" || -z "$prefix" ]]; then
    echo "Usage: $0 <file> <prefix>"
    exit 1
fi

# escape backslashes (and dots/brackets just in case) for sed
escaped_prefix=$(printf '%s\n' "$prefix" | sed 's/[][\.*^$(){}?+|/]/\\&/g')

# strip Windows \r, remove prefix at start of line, and convert \ to /
sed -e 's/\r$//' \
    -e "s|^${escaped_prefix}||" \
    -e 's|\\|/|g' \
    "$file" > "${file%.*}_mpd.${file##*.}"



# $> ~/bin/fix4mpd.sh "<file_name>.m3u" "H:\mnt\music\"

# input line ...
# H:\mnt\music\albums\Alice Cooper\1972 - School's Out\01. School's Out.mp3
# output  line ...
# albums/Alice Cooper/1972 - School's Out/01. School's Out.mp3
