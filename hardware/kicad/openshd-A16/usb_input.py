"""Autonomous USB input network, shared by the power sheet and fit PCB."""
PART = 'TPS259470ARPWR'
PINS = 'EN_UVLO OVLO AUXOFF FLT IN OUT DVDT GND ILM ITIMER'
NETS = 'USB_UV USB_OV - - VBUS_RAW VBUS_SAFE USB_RAMP GND USB_ILM -'
# Reference, value, position, nodes. Keep the BQ divider local to U4.
NETWORK = [
    ('R108','24.9k 0.1%',120,26,'VBUS_RAW','USB_UV'),
    ('R109','10k 0.1%',120,28,'USB_UV','GND'),
    ('R110','82k 0.1%',120,30,'VBUS_RAW','USB_OV'),
    ('R111','10k 0.1%',120,32,'USB_OV','GND'),
    ('R112','1.30k 0.1%',128,28,'USB_ILM','GND'),
    ('C201','10n 16V',128,30,'USB_RAMP','GND'),
    ('R113','9.09k 0.1%',131,49,'REGN','CHG_ILIM'),
    ('R114','10k 0.1%',134,49,'CHG_ILIM','GND'),
]

def efuse_pads():
    # TI RPW0010A, component side. Split each L into abutting rectangles.
    pads=[]
    for i,net in enumerate(NETS.split(),1):
        signal=None if net=='-' else net
        if i in (5,6):
            pads.append((i,(-1 if i==5 else 1)*.25,0,.3,2.4,signal))
            continue
        side=-1 if i<5 else 1
        row=i if i<5 else 11-i
        y=(-.7,-.225,.225,.7)[row-1]
        end=row in (1,4)
        pads.append((i,side*.9,y,.6,.3 if end else .25,signal))
        if end:
            pads.append((i,side*.725,(-1 if row==1 else 1)*1.025,.25,.35,signal))
    return pads
