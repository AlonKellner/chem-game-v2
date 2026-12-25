#!/usr/bin/env bash
# (Stage 1394) main's commit now, as sha=...; empty where git does not answer
sha=$(git ls-remote origin refs/heads/main 2> /dev/null | cut -f1)
[[ $sha =~ ^[0-9a-f]{40}$ ]] || sha=""
echo "sha=$sha"
