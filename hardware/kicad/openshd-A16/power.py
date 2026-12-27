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
    footprint = {'U21':'A16:TI_RPW0010A','U20':'A16:HUSB238_DFN10_EP','U4':'A16:TI_RQM0029A','U24':'Package_TO_SOT_SMD:SOT-23','D14':'LED_SMD:LED_Kingbright_KPA-3010_3x2x1mm'}.get(ref,'')
    footprint = {'U25':'Package_SO:TSSOP-14_4.4x5mm_P0.65mm',
                 'C254':'Capacitor_SMD:C_0402_1005Metric'}.get(ref, footprint)
    fields=lambda a,b: f'''(property "Reference" "{ref}" (at {a} {b} 0) {font})
(property "Value" "{value}" (at {a} {b-2.54} 0) {font})'''
    if footprint:
        original_fields = fields
        fields = lambda a,b: original_fields(a,b) + f'\n(property "Footprint" "{footprint}" (at {a} {b} 0) (effects (font (size 1 1)) (hide yes)))'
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
        if (ref in ('U21','U25','D14') and net=='-') or (ref=='U20' and pin=='GATE'):
            items.append(f'(no_connect (at {x+dx:.3f} {y+dy:.3f}) (uuid "{uid(ref+str(i))}"))')
        if net!='-':
            align='right' if side<0 else 'left'
            items.append(f'(label "{net}" (at {x+dx:.3f} {y+dy:.3f} {180-angle}) (effects (font (size 1.27 1.27)) (justify {align} bottom)) (uuid "{uid(ref+str(i))}"))')
    libs.append(f'''(symbol "{ident}" (pin_names (offset 1.27)) (in_bom yes) (on_board yes)
{fields(0,h+5.08)}
(symbol "{ref}_0_1" (rectangle (start {-w} {h}) (end {w} {-h}) (stroke (width 0.254) (type default)) (fill (type background))))
(symbol "{ref}_1_1" {''.join(pins)}))''')
    instances=''.join(f'(pin "{i+1}" (uuid "{uid(ref+"pin"+str(i))}"))' for i in range(len(names)))
    items.append(f'''(symbol (lib_id "{ident}") (at {x} {y} 0) (unit 1) (in_bom yes) (on_board yes) (dnp yes)
(uuid "{uid(ref)}") {fields(x,y-h-2.54)} {instances}
(instances (project "Power" (path "/{root}" (reference "{ref}") (unit 1)))))''')

note(20,17,'OPENSHD     /     A16     +     USB-C, 2S power path and switched 5 V',3)
note(20,25,'HOLD     /     Standalone design study. X blocks are unresolved interfaces. PD-only charge study. No charging or build approval.')
note(20,38,'01    USB-C and autonomous PD',2)
note(155,38,'02    Single-input charger and protected pack',2)
note(320,38,'03    Switched supply',2)
block('X1','USB-C + ESD / HOLD',76.2,63.5,'VBUS CC1 CC2 GND DP DM','VBUS_RAW CC1 CC2 GND USB_DP USB_DM')
block('U20','HUSB238_002DD',76.2,111.76,'VIN D+ D- CC1 CC2 SDA SCL VSET ISET GATE GND','VBUS_RAW - - CC1 CC2 - - PD_VSET PD_ISET - GND')
block('U21',usb.PART,76.2,152.4,usb.PINS,usb.NETS)
note(425,48,'04    USB input protection and BQ clamp',2)
for i,(ref,value,_,_,a,b) in enumerate(usb.NETWORK):
    block(ref,value,480.06,63.5+i*15.24,'~ ~',a+' '+b)
block('X3','USB isolation / ESP32-S3',76.2,182.88,'DP DM IO19 IO20','USB_DP USB_DM ESP_DM_HOLD ESP_DP_HOLD')
block('U4','BQ25798RQMR',228.6,91.44,
'STAT VBUS VBUS BTST1 REGN D+ D- VAC2 VAC1 ACDRV2 ACDRV1 QON CE_N SCL SDA TS ILIM_HIZ BATP BTST2 PROG INT BAT BAT SDRV SYS SW2 GND SW1 PMID',
'CHG_STAT VBUS_SAFE VBUS_SAFE BTST1 REGN - - VBUS_SAFE VBUS_SAFE GND GND - GND CHG_SCL CHG_SDA TS CHG_ILIM BATP BTST2 PROG - PACK_P PACK_P SDRV BUCK_IN SW2_CH GND SW1_CH PMID')
note(425,245,'05    Input-powered charging indicator',2)
block('U24','TLV76033DBZR',480.06,270.51,'OUT IN GND','CHG_LED_3V3 VBUS_SAFE GND')
bank_parts = [
    ('C252','1u/25V','~ ~','VBUS_SAFE GND'),
    ('C253','1u/10V','~ ~','CHG_LED_3V3 GND'),
    ('R242','1k','~ ~','CHG_LED_3V3 CHG_LED_A'),
    ('D14','KPA-3010SECK-J3 amber','K A NC','CHG_STAT CHG_LED_A -'),
]
for i,(ref,value,names,signals) in enumerate(bank_parts):
    block(ref,value,480.06,292.1+i*15.24,names,signals)
block('X4','Protected 2S interface / HOLD',228.6,154.94,'P+ P- NTC NTC_RET','PACK_P GND TS GND')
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

block('X7','ESP32-S3 / host boundary',464.82,223.52,'IO19 IO20 SCL SDA','ESP_DM_HOLD ESP_DP_HOLD SCL6 SDA5')
bank(53.34,"""C101 1u/25V VBUS_RAW GND
R101 6.04k_1% PD_VSET GND
R102 22.6k_1% PD_ISET GND
R103 6.04k_1% PROG GND
R104 100R PACK_P BATP
C102 1n/50V SDRV GND
C103 4.7u/10V REGN GND
R105 5.24k_1% REGN TS
R106 30.31k_1% TS GND""")
bank(147.32,"""L101 1uH_ISAT_TBD SW1_CH SW2_CH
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
note(20,367,'9 V PD only. Validate U20 factory current, reset transients and U21 limits before connecting cells. No 5 V charging.')
note(20,375,'Open IC pins require disposition. Verify pack protection, TS curve, reset behaviour, USB role and leakage before release.')
note(20,383,'Pin numbers on X blocks are logical ports only. See README for sources and open checks.')
s=f'(kicad_sch (version 20250114) (generator "eeschema") (uuid "{root}") (paper "A2")\n(lib_symbols\n'+ '\n'.join(libs)+')\n'+'\n'.join(items)+'\n(sheet_instances (path "/" (page "1"))))\n'
Path(__file__).with_name('Power.kicad_sch').write_text(s,encoding='utf8')
