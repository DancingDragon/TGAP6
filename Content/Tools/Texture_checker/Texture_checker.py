#Copyright Full House & Carl Holgersson :P

import os
import subprocess
from tkinter import messagebox

class Texture:
    def __init__(self, name, location):
        self.name = name #Name ex: "T_Bingus_C", no file extention
        self.location = location #Directory of source files

        self.width = None #Width of the image, should always be in power of 2
        self.height = None #Height of the image, should always be in power of 2
        self.power2 = None #True / False if in power of 2

        self.uasset = None #Exists in correct location: True / False
        self.dds = None #Exists in correct location: True / False (will currently always be True)
        self.tga = None #Exists in correct location: True / False

        self.should_convert = None #True / False if texture should be recompressed with new format.
        self.dds_format = None #The compression format the dds files currently uses
        self.desired_dds_format = None #The compression format the dds files should use(based of the suffix) "None" if unknown.

        self.correct_prefix = None #True / False
        self.correct_suffix = None #True / False

    #debug print values
    def show_current(self):
        print(f'\n\nName: {self.name}\nLocation: "{self.location}"\n\nWidth: {self.width} px\nHeight: {self.height} px\nIs in power of 2?: {self.power2}\n\nDoes .uasset exist?: {self.uasset}\nDoes .dds exist?: {self.dds}\nDoes .tga exist?: {self.tga}\n\nShould be recompressed with new format: {self.should_convert}\nCurrent dds compresison: {self.dds_format}\nDesired dds compression: {self.desired_dds_format}\n\nCorrect suffix: {self.correct_suffix}\nCorrect prefix: {self.correct_prefix}')


#Get current directory
SourceContent_path = os.getcwd().replace("\\", "/")
perforce_path = SourceContent_path.replace("/SourceContent", "/")


#Make sure texdiag is installed.
try:
    subprocess.run("texdiag --version", creationflags=subprocess.CREATE_NO_WINDOW)
except:
    if messagebox.askyesno(icon="warning", title="Warning", message='"texdiag" is not installed, do you wish to install the prerequisite?'):
        subprocess.run("winget install Microsoft.DirectXTex.Texdiag --accept-package-agreements --silent", creationflags=subprocess.CREATE_NO_WINDOW)
        messagebox.showinfo(title="Success", message='"texdiag" was successfully install, program is now ready to run.')
    else:
        messagebox.showerror(title="Failure", message='"texdiag" is required for this app to run, please install it.')
    
else:
    #Find all .dds textures.
    textures = []
    for root, dirs, files in os.walk(SourceContent_path):
        for file in files:
            full_path = os.path.join(root, file) 
            if file.endswith(".dds"):
                tex_name = file.split(".")[0]
                tex_location = full_path.split("/")[-1].replace(SourceContent_path,"/SourceContent").replace(f'{tex_name}.dds', "")
                textures.append(Texture(tex_name, tex_location))

#Check if dds, tga, uasset exists.
for tex in textures:
    tex.dds = os.path.isfile(f"{perforce_path}{tex.location}{tex.name}.dds")
    tex.tga = os.path.isfile(f"{perforce_path}{tex.location}{tex.name}.tga")
    tex.uasset = os.path.isfile(f"{perforce_path}{tex.location.replace("SourceContent", "UnrealProjectFolder/Content")}{tex.name}.uasset")

#Get Current compression format, image width and height.
for tex in textures:
    texdiag = subprocess.run(f"texdiag info {perforce_path}{tex.location}{tex.name}.dds", capture_output=True, text=True, creationflags=subprocess.CREATE_NO_WINDOW)
    texdiag_list = texdiag.stdout.split("\n")
    tex.width = texdiag_list[4].split(" ")[10]
    tex.height = texdiag_list[5].split(" ")[9]
    tex.dds_format = texdiag_list[9].split(" ")[9]

#Check Prefix
for tex in textures:
    if tex.name.split("_")[0] == "T":
        tex.correct_prefix = True
    else:
        tex.correct_prefix = False

#Check suffix and desired format based on it
for tex in textures:
    match tex.name.split("_")[-1]:
        case "C":
            tex.desired_dds_format = "BC7_UNORM_SRGB"
            tex.correct_suffix = True
        case "M":
            tex.desired_dds_format = "BC7_UNORM"
            tex.correct_suffix = True
        case "N":
            tex.desired_dds_format = "BC5_UNORM"
            tex.correct_suffix = True
        case "FX":
            tex.desired_dds_format = "BC7_UNORM"
            tex.correct_suffix = True
        case "UI":
            tex.desired_dds_format = "BC7_UNORM_SRGB"
            tex.correct_suffix = True
        case _:
            tex.correct_suffix = False

#Check if dds should be rexported with correct settings.
for tex in textures:
    if tex.desired_dds_format:
        if tex.dds_format == tex.desired_dds_format:
            tex.should_convert = False
        else:
            tex.should_convert = True

#Check if image is in power of 2
allowed_powers_of_two = {1,2,4,8,16,32,64,128,256,512,1024,2048,4096,8192}
for tex in textures:
    if (int(tex.width) in allowed_powers_of_two) and (int(tex.height) in allowed_powers_of_two):
        tex.power2 = True
    else:
        tex.power2 = False

############################################# Show Results to User #############################################

#Show user all textures that aren't in power of two.
message = []
for tex in textures:
    if tex.power2 == False:
        message.append(f'"{tex.location}{tex.name}"\n')
if message:
    messagebox.showwarning(title="Textures not in powers of two.", message="".join(message))

#Show user all textures with incorrect prefixes.
message = []
for tex in textures:
    if tex.correct_prefix == False:
        message.append(f'"{tex.location}{tex.name}"\n')
if message:
    messagebox.showwarning(title="Textures with incorrect prefix.", message="".join(message))

#Show user all textures with incorrect suffix.
message = []
for tex in textures:
    if tex.correct_suffix == False:
        message.append(f'"{tex.location}{tex.name}"\n')
if message:
    messagebox.showwarning(title="Textures with incorrect suffix.", message="".join(message))

#Show user all textures with incorrect compression.
message = []
for tex in textures:
    if tex.should_convert == True:
        message.append(f'"{tex.location}{tex.name}"\n')
if message:
    messagebox.showwarning(title="Textures with incorrect compression.", message="".join(message))

#Show user all textures that are missing its tga sourcefile.
message = []
for tex in textures:
    if tex.tga == False:
        message.append(f'"{tex.location}{tex.name}"\n')
if message:
    messagebox.showwarning(title="Textures without a source .tga file.", message="".join(message))

#Show user all textures that are missing its uasset.
#message = []
#for tex in textures:
#    if tex.tga == False:
#        message.append(f'"{tex.location}{tex.name}"\n')
#if message:
#    messagebox.showwarning(title="Textures not in unreal.", message="".join(message))
