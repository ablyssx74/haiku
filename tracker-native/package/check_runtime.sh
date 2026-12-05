#!/bin/sh
# Fails if a program in the folder given needs more of the gcc runtime than gcc_syslibs 13.3.0 has (what Haiku and RenkuOS
# images come with, and all the package can count on): it would not load there.
newer='Name: (CXXABI_1\.3\.(1[5-9]|[2-9][0-9])|GLIBCXX_3\.4\.(3[3-9]|[4-9][0-9])|GCC_(1[4-9]|[2-9][0-9])\.)'
command -v readelf >/dev/null || { echo "check_runtime: readelf is not installed" >&2; exit 1; }
bad=$(find "$1" -type f | while read -r file; do
	readelf -V "$file" 2>/dev/null | grep -Eo "$newer[0-9.]*" | sort -u | sed "s|^Name:|$file needs|"
done)
[ -z "$bad" ] && exit 0
echo "check_runtime: needs a newer gcc_syslibs than 13.3.0:" >&2
echo "$bad" >&2
exit 1
