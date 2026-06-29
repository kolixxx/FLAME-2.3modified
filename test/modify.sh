#!/bin/sh

SCRIPT=modify.py
DATA="test*.dat.bz2"

# Create pipes
mkfifo pipe1
mkfifo pipe2

# start flame
../src/Netflowv9Reader $DATA pipe1 &
../src/FlowModifier pipe1 pipe2 $SCRIPT &
../src/Netflowv9Writer pipe2 modify

# Remove the pipes
rm -f pipe1
rm -f pipe2
