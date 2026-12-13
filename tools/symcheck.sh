#!/bin/sh
# symcheck.sh OBJ... - checks the external names of the objects for the VMS
# linker: unique in their first 31 characters, ignoring case.
# Prints the names over 31 characters, and the clashes. Exit 1 on a clash.
nm -g "$@" 2>/dev/null |
awk '$2 ~ /^[TDBCSR]$/ { n = $3; sub(/^_/, "", n); print n }' | sort -u |
awk '{ if (length($0) > 31) print "long: " $0
       k = tolower(substr($0, 1, 31))
       if (k in seen) { print "clash: " seen[k] " " $0; bad = 1 } else seen[k] = $0 }
     END { exit bad }'
