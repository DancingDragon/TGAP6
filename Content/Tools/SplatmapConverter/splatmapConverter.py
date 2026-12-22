from PIL import Image
import os
from os import listdir
import re
dir_path = os.path.dirname(os.path.realpath(__file__))
from os import listdir, path
from subprocess import run, CREATE_NO_WINDOW
from tkinter import messagebox
# Get all images in current folder

imagedict = {}

regex = ".*(x\\d_y\\d).png"

images = []
for image in os.listdir(dir_path):
    if (image.endswith(".png")):
        # Open the images and convert to grayscale ('L' mode)
        
        match = re.search(regex, image)
        if(match != None):
            if (match.group(1) not in imagedict):
                imagedict[match.group(1)] = []
            
            if (len(imagedict[match.group(1)]) >= 3):
                continue
            imagedict[match.group(1)].append(Image.open(image).convert('L'))
            

for imgname, images in imagedict.items():
    width, height = images[0].size
    black_channel = Image.new("L", (width, height), 0)
    print(imgname)
    # Merge using RGB format
    # Image 1 -> Red, Image 2 -> Green, Image 3 -> Blue
    # add missing channels as just black for if you have differing amount of splatmaps MAX4
    for x in range(3-len(images)):
        images.append(black_channel)

    merged_image = Image.merge("RGB", images)
    #rotated_img = merged_image.transpose(Image.ROTATE_180)
    rotated_img = merged_image

    # Rescale and Save the combined image.. newsize is closest powerof2 kinda...
    neww = 2
    newh = 2

    while neww < 0.9* width:
        neww*=2
    while newh < 0.9* height:
        newh*=2

    resized_image = rotated_img.resize((neww, newh))

    name = "T_{0}({1},{2})_FX.png".format(imgname, width, height)
    resized_image.save(name)


    #Copyright Full House & Carl Holgersson :P

    #Make sure texconv is installed
    try:
        run("texconv --version", creationflags=CREATE_NO_WINDOW)
    except:
        if messagebox.askyesno(icon="warning", title="Warning", message='"texconv" is not installed, do you wish to install the prerequisite?'):
            run("winget install Microsoft.DirectXTex.Texconv --accept-package-agreements --silent")
            messagebox.showinfo(title="Success", message='"texconv" was successfully install, program is now ready to run.')
        else:
            messagebox.showerror(title="Failure", message='"texconv" is required for this app to run, please install it.')
        
    else:
        #Store all commands for later execution.
        commands = []
        #Find all .tga textures
        #Generate all targa texconv commands.
        commandstring = "texconv --format BC7_UNORM --mip-levels 0 -nologo --overwrite {0}".format(name)
        commands.append(commandstring)
        
        #Do the actually conversion thorugh texconv.
        for command in commands:
            run(command, creationflags=CREATE_NO_WINDOW)
    os.remove(name)