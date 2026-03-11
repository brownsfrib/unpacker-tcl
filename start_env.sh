#!/bin/bash

basePath=$(pwd)
imgName="general-unpacker"

BINDINGS="--bind /usr/opt/opt-bullseye:/usr/opt,/mnt/misc/sw/indep \
            --bind /scratch,/mnt/misc/sw/x86_64/all \
            --bind /usr/lib/x86_64-linux-gnu/modulecmd.tcl \
	    --bind /usr/opt:/non-container"
IMAGE="/usr/opt/nscl-bullseye.img"
export TZ=America/New_York

#  Exactly how we do things depends on whether or not
#  We've got apptainer or singularity:

if command -v apptainer &>/dev/null
then
    export APPTAINER_SHELL=/bin/bash
    apptainer shell $BINDINGS $IMAGE --rcfile $basePath/shell/shellrc
else
    export SINGULARITY_SHELL=/bin/bash
    singularity shell $BINDINGS $IMAGE --rcfile $basePath/shell/shellrc
fi

