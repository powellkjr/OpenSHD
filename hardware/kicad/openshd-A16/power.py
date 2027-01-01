"""Generate an independent KiCad 9 power study."""
from pathlib import Path
import usb_input as usb
from uuid import uuid5,NAMESPACE_URL
def uid(key):
    return str(uuid5(NAMESPACE_URL,'OpenSHD/A16/power/'+key))

root=uid('root')
libs,items=[],[]
font='(effects (font (size 1.27 1.27)))'
def note(x,y,s,size=1.6):
    items.append(f'(text "{s}" (at {x} {y} 0) (effects (font (size {size} {size})) (justify left)) (uuid "{uid(s)}"))')

def block(ref,value,x,y,names,nets):
    names,nets=names.split(),nets.split()
    assert len(names)==len(nets)
    n=(len(names)+1)//2
    w=17.78 if n>1 else 5.08
    h=n*2.54
    ident='A16:'+ref
    footprint = {'U21':'A16:TI_RPW0010A','U20':'Package_SO:SSOP-10-1EP_3.9x4.9mm_P1mm_EP2.1x3.3mm',
                 'U4':'A16:TI_RQM0029A','U24':'Package_TO_SOT_SMD:SOT-23',
                 'D14':'A16:LiteOn_LTST-S310F2KT'}.get(ref,'')
    footprint = {'U25':'Package_SO:TSSOP-14_4.4x5mm_P0.65mm',
                 'U28':'Package_SO:VSSOP-10_3x3mm_P0.5mm',
                 'R263':'Resistor_SMD:R_1206_3216Metric',
                 'R264':'Resistor_SMD:R_0603_1608Metric',
                 'R265':'Resistor_SMD:R_0402_1005Metric',
                 'C259':'Capacitor_SMD:C_0402_1005Metric',
                 'U6':'Package_SO:SOIC-14_3.9x8.7mm_P1.27mm',
                 'U29':'A16:TI_DCU0008A',
                 'U30':'Package_SO:TSSOP-14_4.4x5mm_P0.65mm',
                 'U31':'Package_SO:TSSOP-14_4.4x5mm_P0.65mm',
                 'U32':'Package_TO_SOT_SMD:SOT-23-6',
                 'U33':'Package_TO_SOT_SMD:SOT-23-6',
                 'U34':'Package_TO_SOT_SMD:SOT-23-6',
                 'Q3':'Package_SO:SOIC-8_3.9x4.9mm_P1.27mm',
                 'Q4':'Package_SO:SOIC-8_3.9x4.9mm_P1.27mm',
                 'Q5':'Package_TO_SOT_SMD:SOT-23',
                 'Q6':'Package_TO_SOT_SMD:SOT-23',
                 'R282':'Resistor_SMD:R_1206_3216Metric',
                 'R283':'Resistor_SMD:R_1206_3216Metric',
                 'F1':'Fuse:Fuse_1206_3216Metric',
                 'TH1':'Resistor_SMD:R_0402_1005Metric',
                 'TH2':'Resistor_SMD:R_0402_1005Metric',
                 'C254':'Capacitor_SMD:C_0402_1005Metric'}.get(ref, footprint)
    if ref.startswith('TP'):
        footprint = 'TestPoint:TestPoint_Pad_D1.5mm'
    fields=lambda a,b: f'''(property "Reference" "{ref}" (at {a} {b} 0) {font})
(property "Value" "{value}" (at {a} {b-2.54} 0) {font})'''
    if footprint:
        original_fields = fields
        fields = lambda a,b: original_fields(a,b) + f'\n(property "Footprint" "{footprint}" (at {a} {b} 0) (effects (font (size 1 1)) (hide yes)))'
    in_bom = 'no' if ref.startswith('TP') else 'yes'
    pins=[]
    for i,(pin,net) in enumerate(zip(names,nets)):
        side=-1 if i<n else 1
        dy=(i%n)*5.08-h+2.54
        dx=side*(w+5.08)
        angle=0 if side<0 else 180
        kind='passive'
        if ref in ('U4','U5','U20','U21'):
            if pin=='OUT':
                kind='power_out'
            elif pin in ('SYS','REGN','SW','SW1','SW2'):
                kind='power_out'
            elif pin in ('SDA','D+','D-','CC1','CC2'):
                kind='bidirectional'
            elif pin in ('INT','STAT','GATE'):
                kind='open_collector'
            elif pin in ('SCL','EN','FB','VSET','ISET','CE_N','TS','PROG','ILIM_HIZ','BATP'):
                kind='input'
        pins.append(f'(pin {kind} line (at {dx} {-dy} {angle}) (length 5.08) (name "{pin}" {font}) (number "{i+1}" {font}))')
        if ref in ('U4','U20','U21','U25','D14','U28','U30','U33','U34') and net=='-':
            items.append(f'(no_connect (at {x+dx:.3f} {y+dy:.3f}) (uuid "{uid(ref+str(i))}"))')
        if net!='-':
            align='right' if side<0 else 'left'
            items.append(f'(label "{net}" (at {x+dx:.3f} {y+dy:.3f} {180-angle}) (effects (font (size 1.27 1.27)) (justify {align} bottom)) (uuid "{uid(ref+str(i))}"))')
    libs.append(f'''(symbol "{ident}" (pin_names (offset 1.27)) (in_bom {in_bom}) (on_board yes)
{fields(0,h+5.08)}
(symbol "{ref}_0_1" (rectangle (start {-w} {h}) (end {w} {-h}) (stroke (width 0.254) (type default)) (fill (type background))))
(symbol "{ref}_1_1" {''.join(pins)}))''')
    instances=''.join(f'(pin "{i+1}" (uuid "{uid(ref+"pin"+str(i))}"))' for i in range(len(names)))
    items.append(f'''(symbol (lib_id "{ident}") (at {x} {y} 0) (unit 1) (in_bom {in_bom}) (on_board yes) (dnp yes)
(uuid "{uid(ref)}") {fields(x,y-h-2.54)} {instances}
(instances (project "Power" (path "/{root}" (reference "{ref}") (unit 1)))))''')

note(20,17,'OPENSHD     /     A16     +     USB-C, 2S power path and switched 5 V',3)
note(20,25,'HOLD     /     Standalone design study. X blocks are unresolved interfaces. No charging or build approval.')
note(20,38,'01    USB-C and autonomous PD',2)
note(155,38,'02    Single-input charger and protected pack',2)
note(320,38,'03    Switched supply',2)
block('X1','USB-C + ESD / HOLD',76.2,63.5,'VBUS CC1 CC2 GND DP DM','VBUS_RAW CC1 CC2 GND USB_DP USB_DM')
block('U20','CH224A',76.2,111.76,
      'VHV CFG2 CFG3 DP DM CC2 CC1 VBUS CFG1 PG# EP',
      'VBUS_RAW - - - - CC2 CC1 VBUS_RAW PD_CFG - GND')
block('U21',usb.PART,76.2,152.4,usb.PINS,usb.NETS)
note(425,48,'04    USB input protection and BQ clamp',2)
for i,(ref,value,_,_,a,b) in enumerate(usb.NETWORK):
    block(ref,value,480.06,63.5+i*15.24,'~ ~',a+' '+b)
block('U4','BQ25792RQMR',228.6,91.44,
'STAT VBUS VBUS BTST1 REGN D+ D- VAC2 VAC1 ACDRV2 ACDRV1 QON CE_N SCL SDA TS ILIM_HIZ BATP BTST2 PROG INT BAT BAT SDRV SYS SW2 GND SW1 PMID',
'CHG_STAT VBUS_SAFE VBUS_SAFE BTST1 REGN USB_DP USB_DM VBUS_SAFE VBUS_SAFE GND GND - CHARGE_CE_N CHG_SCL CHG_SDA TS CHG_ILIM BATP BTST2 PROG - PACK_P PACK_P SDRV BUCK_IN SW2_CH GND SW1_CH PMID')
note(425,245,'05    Input-powered charging indicator',2)
block('U24','TLV76033DBZR',480.06,270.51,'OUT IN GND','CHG_LED_3V3 VBUS_SAFE GND')
bank_parts = [
    ('C252','1u/25V','~ ~','VBUS_SAFE GND'),
    ('C253','1u/10V','~ ~','CHG_LED_3V3 GND'),
    ('R242','10k','~ ~','CHG_LED_3V3 CHG_STAT'),
]
for i,(ref,value,names,signals) in enumerate(bank_parts):
    block(ref,value,480.06,292.1+i*15.24,names,signals)
block('U25','TMUX1511PWR',480.06,369.57,
      'SEL1 S1 D1 SEL2 S2 D2 GND D3 S3 SEL3 D4 S4 SEL4 VDD',
      '3V3 SDA5 CHG_SDA 3V3 SCL6 CHG_SCL GND - - GND - - GND 3V3')
block('C254','100n/16V',480.06,397.51,'~ ~','3V3 GND')
block('U5','AP63301WU-7',381,66.04,'FB EN VIN GND SW BST','BUCK_FB BUCK_EN BUCK_IN GND BUCK_SW BUCK_BST')
block('SW4','SPDT / verify terminals',381,106.68,'OFF COM ON','GND BUCK_EN BUCK_IN')
block('X6','Load interface',381,142.24,'5V GND','SYS_5V GND')
note(327,169,'OFF grounds EN. SYS remains on BUCK_IN.')
note(327,176,'No direct VBUS feed to ESP32 or SYS_5V.')
note(327,183,'Check switch rating and EN limits before use.')
def bank(x,rows):
    for i,row in enumerate(rows.splitlines()):
        ref,value,a,b=row.split()
        block(ref,value.replace('_',' '),x,208.28+i*15.24,'~ ~',a+' '+b)

block('X7','ESP32-S3 / host boundary',464.82,223.52,'SCL SDA','SCL6 SDA5')
bank(53.34,"""C101 1u/25V VBUS_RAW GND
R101 6.8k_1% PD_CFG GND
R103 6.04k_1% PROG GND
R104 100R PACK_P BATP
C102 1n/50V SDRV GND
C103 4.7u/10V REGN GND
R105 10k_1% REGN TS
R106 10k_1% TS GND""")
bank(147.32,"""L101 FXL0420-1R5-M SW1_CH SW2_CH
C104 47n/16V BTST1 SW1_CH
C105 47n/16V BTST2 SW2_CH
C106 10u/25V VBUS_SAFE GND
C107 10u/25V VBUS_SAFE GND
C108 100n/25V VBUS_SAFE GND
C109 10u/16V PACK_P GND
C110 10u/16V PACK_P GND""")
bank(236.22,"""C111 10u/25V PMID GND
C112 10u/25V PMID GND
C113 10u/25V PMID GND
C114 100n/25V PMID GND
C115 10u/16V BUCK_IN GND
C116 10u/16V BUCK_IN GND
C117 10u/16V BUCK_IN GND
C118 10u/16V BUCK_IN GND
C119 10u/16V BUCK_IN GND
C120 100n/16V BUCK_IN GND""")
bank(335.28,"""C14 10u/16V BUCK_IN GND
C15 22u/10V SYS_5V GND
C16 22u/10V SYS_5V GND
C17 100n/16V BUCK_BST BUCK_SW
L2 6.8uH BUCK_SW SYS_5V
R13 158k_1% SYS_5V BUCK_FB
R14 30.1k_1% BUCK_FB GND
C121 47p SYS_5V BUCK_FB
R107 100k BUCK_EN GND""")
note(20,367,'U21 UVLO is nominally 4.19 V. U20 requests 9 V; U4 owns D+/D- input detection. Qualify fallback source current.')
note(20,375,'Open IC pins require disposition. Verify pack protection, TS curve, reset behaviour, USB role and leakage before release.')
note(20,383,'Pin numbers on X blocks are logical ports only. See README for sources and open checks.')
note(660, 38, '06    Dual-cell hardware temperature cutoff', 2)
block('U6', 'LMV339IDR', 710, 91.44,
      'OUT2 OUT1 V+ IN1- IN1+ IN2- IN2+ IN3- IN3+ IN4- IN4+ V- OUT4 OUT3',
      'CHG_OK CHG_OK REGN TEMP_HOT NTC1_SCALED NTC1_SCALED TEMP_COLD TEMP_HOT NTC2_SCALED NTC2_SCALED TEMP_COLD GND CHG_OK CHG_OK')
block('U27', 'TLV809EA43DBZR', 835, 71.12, 'RESET GND VDD', 'REGN_READY GND REGN')
block('Q1', 'AO3400A', 835, 111.76, 'G S D', 'CHG_OK GND CHARGE_CE_N')
block('TH1', 'NCP15XH103F03RC', 685, 142.24, '1 2', 'NTC1 GND')
block('TH2', 'NCP15XH103F03RC', 785, 142.24, '1 2', 'NTC2 GND')
bank(685, """R255 33k_1% REGN NTC1
R256 33k_1% REGN NTC2
R257 47.5k_1% REGN TEMP_COLD
R258 9.53k_1% TEMP_COLD TEMP_HOT
R259 3.92k_1% TEMP_HOT GND""")
bank(785, """R260 10k_1% REGN_READY CHG_OK
R261 20k_1% CHG_OK GND
R262 10k_1% CHG_LED_3V3 CHARGE_CE_N
C255 100n/16V NTC1 GND
C256 100n/16V NTC2 GND
C257 100n/16V REGN GND
C258 100n/16V REGN GND""")
bank(880, """R266 100k_1% NTC1 NTC1_SCALED
R267 100k_1% NTC1_SCALED GND
R268 100k_1% NTC2 NTC2_SCALED
R269 100k_1% NTC2_SCALED GND
R270 4.7M_1% CHG_OK NTC1_SCALED
R271 4.7M_1% CHG_OK NTC2_SCALED
R272 1M_1% CHG_OK TEMP_COLD""")
note(660, 330, 'U6 sinks CHG_OK on a temperature fault. U27 qualifies REGN before Q1 may pull CE low.')
note(660, 341, 'HOLD: validate U24 startup, CE logic margin, cell limits, cutoff chatter and sensor thermal lag.')
note(525, 48, 'Battery charge current sense / HOLD', 2)
block('U28', 'INA300AIDGSR', 574.04, 81.28,
      'IN+ IN- LIMIT ENABLE ALERT# LATCH DELAY GND VS HYS',
      'PACK_P PACK_PROTECTED_P FAST_LIMIT CHG_LED_3V3 FAST_OK_N GND CHG_LED_3V3 GND CHG_LED_3V3 -')
bank(574.04, """R263 WSLP1206R0200FEA PACK_P PACK_PROTECTED_P
R264 CRCW0603600RFKEA FAST_LIMIT GND
R265 10k CHG_LED_3V3 FAST_OK_N
C259 100n/50V CHG_LED_3V3 GND""")
note(525, 280, '12 mV nominal trip. Route separate Kelvin traces to the shunt lands.')
note(525, 289, 'FAST_OK_N asserts low. Qualify it with REGN_READY and steady charging in the RGB circuit.')
note(930, 38, '08    Autonomous charge indication / HOLD', 2)
block('U29', 'SN74LVC1G123DCUR', 1003.3, 76.2, 'A# B CLR# GND Q CEXT REXT VCC',
      'CHARGE_ACTIVE CHG_STAT REGN_READY GND STAT_FAULT BLINK_C BLINK_RC CHG_LED_3V3')
block('U30', 'SN74HCS14PWR', 1003.3, 147.32, '1A 1Y 2A 2Y 3A 3Y GND 4Y 4A 5Y 5A 6Y 6A VCC',
      'STAT_FILTER CHARGE_ACTIVE STAT_FAULT STAT_NO_FAULT RED_FAULT RED_CLEAR GND DISPLAY_ACTIVE RGB_GREEN_K RGB_RED_K RED_ON - GND CHG_LED_3V3')
block('U31', 'SN74HCS00PWR', 1003.3, 230.5, '1A 1B 1Y 2A 2B 2Y GND 3Y 3A 3B 4Y 4A 4B VCC',
      'CHG_OK STAT_NO_FAULT RED_FAULT CHARGE_ACTIVE RED_CLEAR RGB_GREEN_K GND AMBER_CLEAR DISPLAY_ACTIVE FAST_OK_N RED_ON RED_CLEAR AMBER_CLEAR CHG_LED_3V3')
block('D14', 'LTST-S310F2KT', 1003.3, 297.18, 'R G B A', 'RGB_RED RGB_GREEN - CHG_LED_3V3')
bank(1117.6, """R273 1M CHG_STAT STAT_FILTER
C260 2.2u/10V STAT_FILTER GND
R274 270k CHG_LED_3V3 BLINK_RC
C261 10u/10V BLINK_RC BLINK_C
R275 1k RGB_RED RGB_RED_K
R276 330R RGB_GREEN RGB_GREEN_K
C262 100n/50V CHG_LED_3V3 GND
C263 100n/50V CHG_LED_3V3 GND
C264 100n/50V CHG_LED_3V3 GND""")
note(930, 323, 'Verify STAT startup, fault blink and charge-complete timing across RC tolerances.')
note(930, 334, 'Fault drives red only. Steady charge drives green; below FAST_OK add red to make amber.')
note(1185, 38, '09    Two-cell pack protection / HOLD', 2)
block('BT1','MY-18650-04-J / cell A positive',1231.9,60.96,'+','CELL_MID')
block('BT2','MY-18650-05-J / cell A negative',1231.9,76.2,'-','CELL_A_NEG')
block('BT3','MY-18650-04-J / cell B positive',1231.9,91.44,'+','CELL_B_POS')
block('BT4','MY-18650-05-J / cell B negative',1231.9,106.68,'-','CELL_MID')
block('F1','1206L300SL16ARG',1358.9,68.58,'1 2','CELL_B_POS PACK_PROTECTED_P')
block('U32','HY2120-CB',1244.6,139.7,'OD OC CS VC VDD VSS',
      'PACK_OD PACK_OC PACK_CS PACK_VC PACK_VDD CELL_A_NEG')
block('Q3','AO4406A',1358.9,116.84,'S S S G D D D D',
      'CELL_A_NEG CELL_A_NEG CELL_A_NEG PACK_OD PACK_FET_D PACK_FET_D PACK_FET_D PACK_FET_D')
block('Q4','AO4406A',1358.9,160.02,'S S S G D D D D',
      'GND GND GND PACK_OC PACK_FET_D PACK_FET_D PACK_FET_D PACK_FET_D')
block('U33','HY2213-BB3A',1244.6,175.26,'NC VDD VSS NC NC OUT',
      '- BAL_A_VDD CELL_A_NEG - - BAL_A_OUT')
block('U34','HY2213-BB3A',1244.6,375.92,'NC VDD VSS NC NC OUT',
      '- BAL_B_VDD CELL_MID - - BAL_B_OUT')
block('Q5','AO3400A',1358.9,205.74,'G S D','BAL_A_OUT CELL_A_NEG BLEED_A')
block('Q6','AO3400A',1358.9,254,'G S D','BAL_B_OUT CELL_MID BLEED_B')
block('R282','62R 0.5W',1358.9,228.6,'1 2','CELL_MID BLEED_A')
block('R283','62R 0.5W',1358.9,276.86,'1 2','CELL_B_POS BLEED_B')
bank(1244.6, """R277 330R CELL_B_POS PACK_VDD
R278 330R CELL_MID PACK_VC
R279 2k GND PACK_CS
C265 100n/50V PACK_VDD CELL_A_NEG
C266 100n/50V PACK_VC CELL_A_NEG
R280 100R CELL_MID BAL_A_VDD
R281 100R CELL_B_POS BAL_B_VDD
C267 100n/50V BAL_A_VDD CELL_A_NEG
C268 100n/50V BAL_B_VDD CELL_MID""")
note(1315, 305, 'BT1–BT4 retain their original cell axes.')
note(1315, 317, 'BB3A drives each N-channel bleed switch active high.')
note(660, 359, '07    Unrouted probe pads (connect during routing)', 2)
probe_nets = (
    'VBUS_RAW', 'VBUS_SAFE', 'REGN', 'CHG_ILIM', 'BUCK_IN', 'PACK_P', 'SYS_5V',
    'NTC1', 'NTC2', 'CHG_OK', 'CHARGE_CE_N', 'CHG_STAT', 'GND', 'GND',
)
for i, net in enumerate(probe_nets):
    block(f'TP{250+i}', net, 670 + (i % 7) * 32, 379 + (i // 7) * 20, '1', net)
s=f'(kicad_sch (version 20250114) (generator "eeschema") (uuid "{root}") (paper "User" 1460 420)\n(lib_symbols\n'+ '\n'.join(libs)+')\n'+'\n'.join(items)+'\n(sheet_instances (path "/" (page "1"))))\n'
Path(__file__).with_name('Power.kicad_sch').write_text(s,encoding='utf8')
