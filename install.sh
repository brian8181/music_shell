#!/usr/bin/env bash
set -euo pipefail

FILE='install.sh'
VERSION='0.0.1'
FILE_DATE='Wed 14 Aug 2024 11:21:46 PM CDT'

FMT_FG_RED='\e[31m'
FMT_FG_GREEN='\e[32m'
FMT_RESET='\e[0m'
PRINT_RED_DEBUG=${FMT_FG_RED}DEBUG${FMT_RESET}
PRINT_GREEN_INFO=${FMT_FG_GREEN}INFO${FMT_RESET}
DATE=$(date "+%H:%M:%S:%s")

# USER SETTING
DEBUG_MSG="$PRINT_RED_DEBUG: "
INFO_MSG="$PRINT_GREEN_INFO: "
VERBOSE=1
DEBUG=1

if [ -n $VERBOSE ]; then
	echo ${VERBOSE:+"File - $FILE"}
	echo ${VERBOSE:+"Version - $VERSION"}
	echo ${VERBOSE:+"Date - $FILE_DATE"}
fi

function PRINT_DEBUG
{
    MSG=${DEBUG_MSG}$1
    echo -e ${DEBUG:+"$MSG"}
}

function PRINT_INFO
{
    MSG=${INFO_MSG}$1
    echo -e ${VERBOSE:+"$MSG"}
}

PRINT_INFO "$FILE -> Running... @ $DATE"
##{ BEGIN YOUR CODE  }##

# load settings
# PRINT_INFO "load settings ..."
# settings.sh

PREFIX="$HOME/.music_shell"
PRINT_INFO "make directory  \"${PREFIX}/\" ..."
mkdir -v -p ${PREFIX}
touch "$PREFIX/.QUEUE"

if [ ! -d "$PREFIX/cache" ]; then
    PRINT_INFO "make directory  \"${PREFIX}/cache\" ..."
    mkdir -v -p "$PREFIX/cache"
    #touch "$PREFIX/config.txt"
fi

# copy all music_shell/src to $HOME/bin
if [ ! -d "$HOME/bin" ]; then
    PRINT_INFO "make directory \"$HOME/bin\" ..."
    # create bin
    mkdir -p "$HOME/bin"
fi

PRINT_INFO "copy all to \"$HOME/bin\" ..."
cp -v -f "${HOME}"/src/music_shell/script/*.sh "$HOME/bin/" > /dev/null
PRINT_INFO "TMP -- install / use mpd versions ..." 
PRINT_INFO "copy \"${HOME}/src/music_shell/mpd/script/*.{sh,awk}\" to \"${HOME}/bin\" ..."
# TMP -- install / use mpd versions
cp -v -f "${HOME}"/src/music_shell/mpd/script/*.{sh,awk} "$HOME/bin/" > /dev/null
cp -v -f "${HOME}"/src/music_shell/mpd/script/*.awk "$HOME/bin/" > /dev/null
cp -v -f "${HOME}"/src/music_shell/utility/*.sh "$HOME/bin/" > /dev/null

# create link
# PRINT_INFO "create link \"$HOME/bin/search\" ..."
# ln -s -v "$HOME/bin/search.sh" "$HOME/bin/search"
# PRINT_INFO "create link \"$HOME/bin/cpl\" ..."
# ln -s -v "$HOME/bin/create_playlist.sh" "$HOME/bin/cpl"
#ln -sf "$HOME/bin/m3u-view.sh" "$HOME/bin/m3v"
ln -sf "$HOME/bin/m3u-view.awk" "$HOME/bin/m3v"
ln -sf "$HOME/bin/m3u-view2.awk" "$HOME/bin/m3v2"
ln -sf "$HOME/bin/m3u-query.sh" "$HOME/bin/m3q"
ln -sf "$HOME/bin/m3u-clean.sh" "$HOME/bin/m3c"
ln -sf "$HOME/bin/m3u-rm_prefix.sh" "$HOME/bin/m3rp"

# db stuff to db
if [ ! -d "$HOME/db" ]; then
    PRINT_INFO "make directory \"$HOME/db\" ..."
    # create db
    mkdir -p "$HOME/db"
fi

PRINT_INFO "copy create.sql to $HOME/db ..."
#cp doc/create.sql "$HOME/db/create.sql"
cp -v -f db/* "$HOME/db/"

PRINT_INFO "Finished installing scripts."
PRINT_INFO "$FILE -> Exiting.   @ $DATE"
