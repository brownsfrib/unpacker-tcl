#8/29/26
# Testing integration of HINP class into unpacker
unpacker create hinp

# <-- point this at wherever your .evt run lives
hinp input stagearea "/mnt/daqtesting/hira/CsITesting/complete"
set RUN 310
hinp input add runs [list $RUN]

# one motherboard block; instance name matches DAQ (hinpa), class HINP
hinp stack module si HINP

hinp tree create Si
Si config \
    -title       "Si" \
    -description "run=%RUN%" \
    -outdir      "/projects/hira/sam/unpacker-26/unpacker-tcl/output/hinp"

# variable-length hit list 
# -channels is the per-event capacity (>= HINP::maxlen = 500)
Si branch si -type hitlist -channels 512

Si add [list $RUN]
