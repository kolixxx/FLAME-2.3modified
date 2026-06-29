#!/bin/sh

SCRIPT=generate.py
DATA="19991_00040080_1187564400.dat.bz2"
EXEDIR="${EXEDIR:-../src}"

# Create pipes
mkfifo pipe1
mkfifo pipe2
mkfifo pipe3

$EXEDIR/Netflowv5Reader $DATA pipe1 &
$EXEDIR/FlowGenerator pipe2 $SCRIPT &
$EXEDIR/FlowMerger pipe3 pipe1 pipe2 &
$EXEDIR/Netflowv5Writer pipe3 ${DATA%.dat.bz2}_inj

# Remove the pipes
rm -f pipe1
rm -f pipe2
rm -f pipe3
