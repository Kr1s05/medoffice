#!/bin/sh
# Starts the program with the sample database in appdata/ next to this
# script. The program keeps its database in the user data folder
# (QStandardPaths::AppDataLocation = $XDG_DATA_HOME/medoffice/medoffice), so
# XDG_DATA_HOME is pointed here for this run only.
dir=$(cd "$(dirname "$0")" && pwd)
XDG_DATA_HOME="$dir/appdata" exec "$dir/medoffice" "$@"
