savedcmd_tsulab.mod := printf '%s\n'   tsulab.o | awk '!x[$$0]++ { print("./"$$0) }' > tsulab.mod
