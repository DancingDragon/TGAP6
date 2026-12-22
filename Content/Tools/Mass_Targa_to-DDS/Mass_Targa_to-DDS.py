#Copyright Full House & Carl Holgersson :P

from P4 import P4, P4Exception
import os
import subprocess
from tkinter import messagebox

SourceContent_path = "C:/Perforce/carl.holgersson_TGA-TA13_Content_&_Unreal_Project/SourceContent" # update with your path to the source content

perforce_port = "ssl:perforce.tga.learnet.se:1666"
perforce_user = "carl.holgersson" # update with your username
perforce_client = "carl.holgersson_TGA-TA13_Content_&_Unreal_Project" # update with your client name


#Make sure texconv is installed
try:
    subprocess.run("texconv --version", creationflags=subprocess.CREATE_NO_WINDOW)
except:
    if messagebox.askyesno(icon="warning", title="Warning", message='"texconv" is not installed, do you wish to install the prerequisite?'):
        subprocess.run("winget install Microsoft.DirectXTex.Texconv --accept-package-agreements --silent")
        messagebox.showinfo(title="Success", message='"texconv" was successfully install, program is now ready to run.')
    else:
        messagebox.showerror(title="Failure", message='"texconv" is required for this app to run, please install it.')
    
else:
    #All commands to be run in the end
    commands = []
    #Find all Targa textures.
    targas = []
    for root, dirs, files in os.walk(SourceContent_path):
        for file in files:
            full_path = os.path.join(root, file)
            full_path = full_path.replace("\\", "/")
            if file.endswith(".tga"):
                targas.append(full_path)


    #Check Prefix and suffix
    for targa in targas:
        filename = targa.split("/")[-1]

        if not filename.startswith("T_"):
            messagebox.showwarning(title="Incorrect Prefix", message=f'"{filename}" does not have the "T_" prefix.\nLocation: {targa}')

        match filename.replace(".tga", "").split("_")[-1]:
            case "C":
                commands.append(f'texconv --format BC7_UNORM_SRGB --mip-levels 0 -nologo --overwrite --srgb-in "{targa}" -o "{targa.replace(targa.split("/")[-1], "")}"')
            case "M":
                commands.append(f'texconv --format BC7_UNORM --mip-levels 0 -nologo --overwrite "{targa}" -o "{targa.replace(targa.split("/")[-1], "")}"')
            case "N":
                commands.append(f'texconv --format BC5_UNORM --mip-levels 0 -nologo --overwrite "{targa}" -o "{targa.replace(targa.split("/")[-1], "")}"')
            case "FX":
                commands.append(f'texconv --format BC7_UNORM --mip-levels 0 -nologo --overwrite "{targa}" -o "{targa.replace(targa.split("/")[-1], "")}"')
            case "UI":
                commands.append(f'texconv --format BC7_UNORM_SRGB --mip-levels 0 -nologo --overwrite --srgb-in "{targa}" -o "{targa.replace(targa.split("/")[-1], "")}"')
            case _:
                messagebox.showerror(title="Failure", message=f"Incorrectly named Targa file({targa}), use correct suffix.")

    try:
        #Connecting to perforce server
        p4 = P4()
        p4.port = perforce_port
        p4.client = perforce_client
        p4.connect()
        print("LOG: Connected to Perforce server:", p4.port)
        print("LOG: Current client workspace:", p4.client)

        #Creating changelist
        change = p4.fetch_change()
        change["Description"] = "Mass Converting all targa textures to DDS, overwriting any existing dds."
        changelist = p4.save_change(change)[0].split()[1]
        print(f"LOG: Changelist {changelist} has been created.")

        #Checkout all dds files
        dds = []
        for targa in targas:
            dds.append(targa.replace(".tga", ".dds"))
        p4.run("edit", "-c", changelist, *dds)

        #Convert files
        print("LOG: starting conversion commands")
        for command in commands:
            texconv =subprocess.run(command, capture_output=True, text=True, creationflags=subprocess.CREATE_NO_WINDOW)
        print("LOG: finnished conversion commands")

        #revert all unchanged files
        result = p4.run("revert", "-a", "-c", changelist)
        print("LOG: Reverted unchanged files:", result)

        
        try:
            p4.run("change", "-d", changelist)
            print(f"LOG: Deleted empty changelist {changelist}")
        except P4Exception as e:
            print(f"LOG: Changelist {changelist} not empty or could not be deleted: {e}")

    except P4Exception as e:
        print("ERROR: Could not connect. Error:", e)
    finally:
        p4.disconnect()
        print("LOG: Disconnected from Perforce server:")
            