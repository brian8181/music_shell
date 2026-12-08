#!/usr/bin/bash

SQL=$1
sqlite3 -list -noheader ~/db/music.db "$SQL"
