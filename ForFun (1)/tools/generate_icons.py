from PIL import Image, ImageDraw, ImageFont
import os

icons = [
    'Annie','Ashe','Irelia','Caitlyn','Bandit','Lux','Leona','Vayne','Ezreal','Sona',
    'Sett','Diana','Morgana','Thresh','Riven','Katarina','Jinx','Zed','Yasuo','Draven'
]

os.makedirs('assets', exist_ok=True)

for name in icons:
    img = Image.new('RGBA', (128,128), (30,30,30,255))
    d = ImageDraw.Draw(img)
    # simple colored circle
    d.ellipse((16,16,112,112), fill=(int(hash(name) & 255), (int(hash(name)>>8) & 255), (int(hash(name)>>16) & 255), 255))
    # draw initial
    try:
        fnt = ImageFont.truetype('arial.ttf', 40)
    except:
        fnt = ImageFont.load_default()
    w,h = d.textsize(name[0], font=fnt)
    d.text(((128-w)/2,(128-h)/2), name[0], font=fnt, fill=(255,255,255,255))
    img.save(os.path.join('assets', name + '.png'))

print('Generated', len(icons), 'icons in assets/')
