#!/usr/bin/env bash

# FILE: 'sql.sh'
# VERSION: '0.0.1'
# FILE_DATE: 'Mon Dec 14 02:27:57 AM CST 2026'
# INFO: db music query 

SQL=$1
sqlite3 -list -noheader ~/db/music.db "$SQL"
