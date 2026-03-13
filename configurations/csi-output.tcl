# 3/13/26
unpacker create csi

csi input stagearea "/mnt/daqtesting/hira/CsITesting/complete"
csi input add runs {232 234 235 236 237}

csi stack module ADC ADCV792

csi tree create CsI
CsI config \
    -title "CsI" \
    -description "run=%RUN%" \
    -outdir "/projects/hira/sam/unpacker-26/dataTest/output/csi"

CsI branch ADC -channels 32 -default -1e4 

CsI add {232 234 235 236 237}

# Adding detector mapping to channels
#for {set ch 0} {$ch < 32} {incr ch} {
#	set det [expr {$ch + 1}]
#	CsI map cQDC $det [list cQDC $ch]
#	CsI map iQDC $det [list iQDC $ch]
#	CsI map TDC  $det [list TDC  $ch]
#}
