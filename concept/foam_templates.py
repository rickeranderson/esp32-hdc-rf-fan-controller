"""Generate full-size cutting patterns for 2 × 10 mm EVA tape. Requires reportlab."""
from pathlib import Path
from math import sqrt
from reportlab.pdfgen import canvas
from reportlab.lib.units import mm
from reportlab.lib.pagesizes import letter
from reportlab.lib.colors import HexColor

pdf = canvas.Canvas(str(Path(__file__).with_name("Foam-templates.pdf")), pagesize=letter)
pdf.setTitle("Britton | Stereo satellite | Foam cutting patterns")
pdf.scale(mm, mm)
ink, teal, pale = map(HexColor, ("#172f43", "#006c69", "#a7c0cb"))
pdf.setLineWidth(.14)

def label(x,y,txt,size=9,bold=False,color=ink):
    pdf.setFont("Helvetica-Bold" if bold else "Helvetica",size/mm)
    pdf.setFillColor(color)
    pdf.drawString(x,y,txt)

def guide(y,width=132):
    pdf.setStrokeColor(pale)
    pdf.setDash(1,.65)
    pdf.rect(20,y,width,10)
    pdf.setDash()
    pdf.setStrokeColor(ink)

label(20,258,"BRITTON    /    STEREO SATELLITE                                    2 mm EVA    /    10 mm tape",10,True,teal)
label(20,246,"Foam cutting patterns",23,True)
label(20,237,"Print at actual size (100%). Disable scaling. Check both axes of the 20 mm square before cutting.")
label(20,231,"Cut the centre of each solid line. Dashed guides show tape edges. Keep the liner on until fitting.")
label(20,217,"01    Speaker seals",13,True,teal)
label(20,210,"Cut four arcs per ring. Each row makes one ring. Use two rings per speaker.")
for i in range(4):
    y=193-14*i
    guide(y)
    for j in range(4):
        x=36.5+33*j
        v=y+5-(21.2+19.35/sqrt(2))/2
        a,b=21.2,19.35
        p=pdf.beginPath()
        p.arc(x-a,v-a,x+a,v+a,45,90)
        p.lineTo(x-b/sqrt(2),v+b/sqrt(2))
        p.arcTo(x-b,v-b,x+b,v+b,135,-90)
        p.close()
        pdf.drawPath(p)
    label(157,y+3.7,("Left" if i<2 else "Right")+"   /   "+str(1+i%2),9,True)
label(20,142,"Butt all four joints without gaps or overlaps. Keep the moving surrounds and grille slots clear.")
label(20,129,"02    Placement check",13,True,teal)
label(20,122,"Lay the cut pieces on these outlines to check one speaker pair. Repeat for the second speaker.")
for x in (42,85.49):
    for radius in (21.2,19.35):
        pdf.circle(x,94,radius)
    pdf.setStrokeColor(pale)
    pdf.line(x-3,94,x+3,94)
    pdf.line(x,91,x,97)
    pdf.setStrokeColor(ink)
label(115,104,"Outer diameter     42.40 mm")
label(115,97,"Inner diameter      38.70 mm")
label(115,90,"Centre spacing     43.49 mm")
label(115,83,"Installed depth       1.60 mm")
label(20,61,"03    Retaining pads",13,True,teal)
guide(45,80)
for i in range(4):
    pdf.rect(23+9*i,48,6,4)
for i in range(6):
    pdf.rect(62+i*6,49,3,2)
pdf.setStrokeColor(pale)
pdf.setDash(1,.65)
pdf.rect(113,45,36,10)
pdf.setDash()
pdf.setStrokeColor(ink)
for x in (119,131,143):
    pdf.circle(x,50,3.5)
    pdf.circle(x,50,1.75)
label(112,39,"Mic backup   /   3 rings",8)
label(112,34,"OD 7    ID 3.5 mm",8)
label(20,39,"Hood   /   4 × 6 by 4 mm",8)
label(62,39,"Radio   /   6 × 3 by 2 mm",8)
label(20,31,"Use three layers per radio pad. Use one layer per hood pad.",8)
label(20,25,"Cast the microphone rings and pads in the same 15A silicone as the speaker bushings.",8)
pdf.rect(168,32,20,20)
label(164,25,"20 × 20 mm check",8,True,teal)
pdf.line(20,17,120,17)
for i in range(11):
    pdf.line(20+10*i,17,20+10*i,19 if i%5 else 20)
label(125,16,"100 mm",8,True)
pdf.showPage()
pdf.save()
