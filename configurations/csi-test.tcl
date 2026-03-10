# 3/10/26
# Testing on Jordan's CsI data with minimal information

unpacker create csi

csi input stagearea "/projects/hira/sam/unpacker-26/dataTest/rawData/csi"
csi input add runs {41}

csi stack module ADC ADCV792

csi tree create CsI
CsI config \
    -title "Jordan testing CsI data" \
    -description "scalerA=%scalerA% scalerB=%scalerB% run=%RUN%" \
    -outdir "/projects/hira/sam/unpacker-26/dataTest/output/csi"

CsI branch ADC -channels 32 -default -1e4 

CsI add {41}

# Adding detector mapping to channels
#for {set ch 0} {$ch < 32} {incr ch} {
#	set det [expr {$ch + 1}]
#	CsI map cQDC $det [list cQDC $ch]
#	CsI map iQDC $det [list iQDC $ch]
#	CsI map TDC  $det [list TDC  $ch]
#}

