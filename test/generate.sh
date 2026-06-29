#!/bin/sh

SCRIPT=generate.py

# Create pipes
mkfifo pipe1

# start flame
../src/FlowGenerator pipe1 $SCRIPT &
../src/Netflowv9Writer pipe1 generate

# Remove the pipes
rm -f pipe1
rm -f pipe2
