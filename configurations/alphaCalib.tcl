# Testing integration of HINP class into unpacker
unpacker create alphaCalib

# <-- point this at wherever your .evt run lives
alphaCalib input stagearea "/user/e23058/hira/stagearea/complete"
set RUN 3
alphaCalib input add runs [list $RUN]

# Stack order must match the readout order in the event:
#   HINP mb A (0x1ff3) -> HINP mb B (0x2ff3) -> V792 geo5 -> V792 geo6 -> V1190
alphaCalib stack module siA  HINP -mbAddress 0x1ff3
alphaCalib stack module siB  HINP -mbAddress 0x2ff3
alphaCalib stack module ADC1 ADCV792
alphaCalib stack module ADC2 ADCV792
alphaCalib stack module TDC  TDC1190 -depth 2 -referenceChannel 0 -nchannels 32

alphaCalib tree create HINP
HINP config \
    -title       "HINP" \
    -description "run=%RUN%" \
    -outdir      "/projects/hira/sam/unpacker-26/unpacker-tcl/output/hinp"

# variable-length hit list 
# -channels is the per-event capacity (>= HINP::maxlen = 500)
HINP branch siA -type hitlist -channels 512
HINP branch siB -type hitlist -channels 512

HINP add [list $RUN]
