#!/bin/sh

set -eu

appdir=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
export LADYBIRD_DISABLE_UPDATE_CHECK=1

for argument do
    case "$argument" in
        --profile|--profile=*|--profile-path|--profile-path=*|--temporary-profile|--test-mode)
            exec "$appdir/usr/bin/Ladybird" --vim-navigation "$@"
            ;;
        --)
            break
            ;;
    esac
done

exec "$appdir/usr/bin/Ladybird" --vim-navigation --profile ladybird-vim "$@"
