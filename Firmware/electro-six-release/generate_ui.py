"""Build-time graphics for the approved 240px layouts; no runtime raster dependencies."""
from pathlib import Path
import math,subprocess,sys
from PIL import Image,ImageDraw
HERE=Path(__file__).resolve().parent
ROOT=HERE
S=4
PINK='#ed42ad'
def scaled(points):return [(round(x*S),round(y*S)) for x,y in points]
def line(im,points,color,width=1):ImageDraw.Draw(im).line(scaled(points),fill=color,width=max(1,round(width*S)),joint='curve')
def rect(im,box,fill,outline=None,radius=0,width=1):
 ImageDraw.Draw(im).rounded_rectangle(tuple(round(v*S) for v in box),round(radius*S),fill=fill,outline=outline,width=max(1,round(width*S)))
def plate():
 im=Image.new('RGB',(240*S,240*S))
 for y in range(240*S):
  color=(8,10,12)
  ImageDraw.Draw(im).line((0,y,240*S,y),fill=color)
 rect(im,(1,1,238,238),None,'#586164',4)
 rect(im,(3,3,236,236),None,'#090c0d',3)
 rect(im,(6,6,233,37),'#1c2224',radius=2)
 line(im,[(7,37),(232,37)],'#4a5154',.6);rect(im,(9,10,12,32),PINK)
 return im
def point(cx,cy,a,r):return cx+math.sin(a)*r,cy-math.cos(a)*r
def gradient_circle(im,cx,cy,r,top,bottom):
 layer=Image.new('RGB',im.size);d=ImageDraw.Draw(layer)
 a=bytes.fromhex(top[1:]);b=bytes.fromhex(bottom[1:])
 for yy in range(round((cy-r)*S),round((cy+r)*S)+1):
  t=(yy/S-(cy-r))/(2*r);c=tuple(max(0,min(255,round(a[i]+(b[i]-a[i])*t))) for i in range(3))
  d.line((round((cx-r)*S),yy,round((cx+r)*S),yy),fill=c)
 mask=Image.new('L',im.size);ImageDraw.Draw(mask).ellipse(tuple(round(v*S) for v in (cx-r,cy-r,cx+r,cy+r)),fill=255);im.paste(layer,(0,0),mask)
def knob(im,cx,cy,scale):
 start=math.radians(225);travel=math.radians(270)
 for i in range(29):
  a=start+travel*i/28;line(im,[point(cx,cy,a,29.5*scale),point(cx,cy,a,(32 if i%7==0 else 31)*scale)],'#929b9d' if i%7==0 else '#596366',.65)
 line(im,[point(cx,cy,start+travel*i/128,27.5*scale) for i in range(129)],'#070a0b',2)
 gradient_circle(im,cx+.8,cy+1.6,24*scale,'#080b0c','#080b0c')
 gradient_circle(im,cx,cy,24*scale,'#697477','#080b0c')
 gradient_circle(im,cx,cy,22.7*scale,'#252d30','#070a0b')
 for i in range(36):
  a=2*math.pi*i/36;line(im,[point(cx,cy,a,20*scale),point(cx,cy,a,22.2*scale)],'#535b60' if i<18 else '#111114',.65)
 gradient_circle(im,cx,cy,19.7*scale,'#242b2e','#151a1c')
 ImageDraw.Draw(im).ellipse(tuple(round(v*S) for v in (cx-19.7*scale,cy-19.7*scale,cx+19.7*scale,cy+19.7*scale)),outline='#454c4e',width=2)
def bezier(p0,p1,p2,p3):
 return [tuple((1-t)**3*p0[j]+3*(1-t)**2*t*p1[j]+3*(1-t)*t*t*p2[j]+t**3*p3[j] for j in range(2)) for t in [i/40 for i in range(41)]]

def icon(kind):
 im=Image.new('RGB',(28*S,24*S),'#1c2224')
 paths=[]
 if kind==0:paths=[bezier((0,9),(4,-3),(8,-3),(12,9))+bezier((12,9),(16,21),(20,21),(24,9))]
 if kind==1:paths=[[(0,16),(4,16),(8,2)]+bezier((8,2),(16,13),(19,16),(24,16))]
 if kind==2:paths=[[(1,3),(7,3),(17,15),(23,15)],[(1,15),(7,15),(17,3),(23,3)],[(20,1),(24,3),(20,5)],[(20,13),(24,15),(20,17)]]
 if kind==3:paths=[[(0,12),(5,12),(9,3),(14,17),(19,8),(24,8)]]
 if kind==4:paths=[[(0,14),(6,14),(10,4),(15,4),(19,14),(24,14)]]
 if kind==5:paths=[[(0,3),(10,3),(16,15),(24,15)]]
 if kind==6:paths=[[(0,16),(0,9),(4,9),(4,16)],[(8,16),(8,3),(12,3),(12,16)],[(16,16),(16,6),(20,6),(20,16)]]
 if kind==7:paths=[[(0,16),(0,10),(5,10),(5,16)],[(9,16),(9,3),(14,3),(14,16)],[(18,16),(18,7),(23,7),(23,16)]]
 if kind==8:paths=[[(0,16),(0,2),(9,2),(12,5),(23,5),(23,16),(0,16)],[(1,8),(22,8)]]
 for path in paths:line(im,[(x+1,y+3) for x,y in path],PINK,1.4)
 return im
assets={};frame=plate();assets['frame']=frame
for name,cy,scale,half in [('knob_top',91,.85,29),('knob_bottom',188,.85,29),('knob_small',190,.57,20)]:
 im=frame.copy();knob(im,63,cy,scale);assets[name]=im.crop(((63-half)*S,(cy-half)*S,(64+half)*S,(cy+half+1)*S))
for i in range(9):assets['icon'+str(i)]=icon(i)
# The landing-page wordmark is bundled for offline firmware builds.

import re
import xml.etree.ElementTree as ET
from PIL import ImageChops
SIZE=(240*S,240*S)
def logo_mask():
    """Rasterize this asset's absolute M/L/C/Z commands, including counters."""
    svg=ET.parse(HERE/'assets/ElectroSixLogo.svg').getroot()
    mask=Image.new('1',SIZE)
    left,top,width,height=map(float,svg.attrib['viewBox'].split())
    scale=216/width
    ns={'svg':'http://www.w3.org/2000/svg'}
    for group in svg.findall('svg:g',ns):
        a,b,c,d,tx,ty=map(float,group.attrib['transform'].removeprefix('matrix(').rstrip(')').split(','))
        def transform(x,y):
            return ((12+(a*x+c*y+tx-left)*scale)*S,
                    (120+(b*x+d*y+ty-top-height/2)*scale)*S)
        for path in group.findall('svg:path',ns):
            tokens=re.findall(r'[A-Za-z]|[-+]?(?:\d*\.\d+|\d+)',path.attrib['d'])
            i=0
            contour=[]
            path_mask=Image.new('1',SIZE)
            def close():
                nonlocal path_mask,contour
                if contour:
                    part=Image.new('1',SIZE)
                    ImageDraw.Draw(part).polygon([transform(x,y) for x,y in contour],fill=1)
                    path_mask=ImageChops.logical_xor(path_mask,part)
                    contour=[]
            while i<len(tokens):
                command=tokens[i]; i+=1
                if command=='Z':
                    close()
                    continue
                if command in ('M','L'):
                    x,y=map(float,tokens[i:i+2]);i+=2
                    if command=='M': close()
                    contour.append((x,y))
                elif command=='C':
                    x1,y1,x2,y2,x3,y3=map(float,tokens[i:i+6]);i+=6
                    x0,y0=contour[-1]
                    for j in range(1,17):
                        t=j/16;u=1-t
                        contour.append((u**3*x0+3*u*u*t*x1+3*u*t*t*x2+t**3*x3,
                                        u**3*y0+3*u*u*t*y1+3*u*t*t*y2+t**3*y3))
                else:
                    raise ValueError(f'Unsupported SVG command: {command}')
            close()
            mask=ImageChops.logical_or(mask,path_mask)
    return mask.convert('L')

im=Image.new('RGB',SIZE,'#101416');im.paste('#ffffff',(0,0),logo_mask())
assets['splash']=im
out=['/* Generated build-time RGB565 row RLE. GPL-3.0-only; logo dbcl Music. */',
     'typedef struct {uint16_t w,h;const uint16_t *row;const uint8_t *data;} ed_image_t;']
total=0
for name,im in assets.items():
 im=im.resize((im.width//S,im.height//S),Image.Resampling.LANCZOS)
 data=[];offsets=[]
 for y in range(im.height):
  offsets.append(len(data));values=[]
  for x in range(im.width):
   r,g,b=im.getpixel((x,y));values.append((r>>3)<<11|(g>>2)<<5|(b>>3))
  i=0
  while i<len(values):
   n=1
   while i+n<len(values) and values[i+n]==values[i] and n<255:n+=1
   data.extend([n,values[i]>>8,values[i]&255]);i+=n
 assert len(data)<65536
 total+=len(data)+2*len(offsets)
 out.append('static const uint8_t ED_IMG_'+name+'_DATA[]={'+','.join(map(str,data))+'};')
 out.append('static const uint16_t ED_IMG_'+name+'_ROW[]={'+','.join(map(str,offsets))+'};')
 out.append('static const ed_image_t ED_IMG_'+name+'={'+str(im.width)+','+str(im.height)+',ED_IMG_'+name+'_ROW,ED_IMG_'+name+'_DATA};')
for size,scale in [('large',.85),('small',.57)]:
 points=[]
 for i in range(129):
  angle=math.radians(225+270*i/128)
  points.append([round(math.sin(angle)*r*scale) for r in [27.5,13.5,20.5]]+[round(-math.cos(angle)*r*scale) for r in [27.5,13.5,20.5]])
 out.append('static const int8_t ED_POINT_'+size+'[129][6]={'+','.join('{'+','.join(map(str,p))+'}' for p in points)+'};')
(HERE/'src/ed_ui_assets.h').write_text('\n'.join(out)+'\n')
args=[sys.executable,str(HERE.parent/'elixir-six-release-upstream/tools/gen_aa_font.py'),str(HERE/'src/ed_ui_fonts.h'),'--huff','EDS,EDM,EDH,EDR,EDP,EDF']
for name,px,weight in [('EDS',8,'Bold'),('EDM',10,'Bold'),('EDH',12,'Bold'),('EDR',12,'Medium'),('EDP',14,'Bold'),('EDF',11,'Bold')]:
 args.extend(['--face',name+'='+str(HERE/('assets/Montserrat-'+weight+'.ttf'))+':'+str(px)+':32-126'])
subprocess.run(args,check=True)
p=HERE/'src/ed_ui_fonts.h';p.write_text(p.read_text().replace(p.read_text().splitlines()[0],'/* Generated Montserrat glyphs; SIL OFL 1.1, see assets/OFL.txt. */'))
print('UI raster data:',total,'bytes')
