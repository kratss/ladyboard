#!/bin/sh

set -eu

appdir=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
export LADYBIRD_DISABLE_UPDATE_CHECK=1

exec "$appdir/usr/bin/Ladybird" --vim-navigation "$@"
