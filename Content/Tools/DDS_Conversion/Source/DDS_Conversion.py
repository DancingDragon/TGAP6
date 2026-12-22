#Copyright Full House & Carl Holgersson :P

from os import listdir, path
from subprocess import run, CREATE_NO_WINDOW
from tkinter import messagebox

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
    targas = []
    files = [f for f in listdir('.') if path.isfile(f)]
    for file in files:
        if file.split(".")[1] == "tga":
            targas.append(file.split(".")[0])

    if not targas:
        messagebox.showerror(title="Failure", message="No targa textures found. Make sure .exe is next to .tga files")
    else:
        #Generate all targa texconv commands.
        for texture in targas:
            if texture.split("_")[0] == "T":
                match texture.split("_")[-1]:
                    case "C":
                        commands.append(f"texconv --format BC7_UNORM_SRGB --mip-levels 0 -nologo --overwrite --srgb-in {texture}.tga")
                    case "M":
                        commands.append(f"texconv --format BC7_UNORM --mip-levels 0 -nologo --overwrite {texture}.tga")
                    case "N":
                        commands.append(f"texconv --format BC5_UNORM --mip-levels 0 -nologo --overwrite {texture}.tga")
                    case "FX":
                        commands.append(f"texconv --format BC7_UNORM --mip-levels 0 -nologo --overwrite {texture}.tga")
                    case "UI":
                        commands.append(f"texconv --format BC7_UNORM_SRGB --mip-levels 1 -nologo --overwrite --srgb-in {texture}.tga")
                    case _:
                        messagebox.showerror(title="Failure", message=f"Incorrectly named Targa file({texture}.tga), use correct suffix.")
            else:
                messagebox.showinfo(icon="error", title="Failure", message=f'Incorrectly named Targa file({texture}.tga), prefix "T_".')
    
    #Do the actually conversion thorugh texconv.
    if commands:
        for command in commands:
            run(command, creationflags=CREATE_NO_WINDOW)
        messagebox.showinfo(title="Success", message=f"{len(commands)} files converted")