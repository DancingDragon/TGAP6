import bpy
from bpy.props import StringProperty
import os
import math

#----->META-DATA
bl_info = {
    "name": "Mr.Preppy",
    "author": "Johan",
    "version": (0, 1, 0),
    "blender": (5, 0, 0),
    "location": "View3D > Sidebar > Mr.Preppy",
    "description": "Asset preparation, validation, game camera preview and FBX export tool",
    "category": "Object",
}

#----->FUNCTIONS

#make sure mesh i selected.
def GetSelectedObject():
    selectedObject = bpy.context.active_object
    
    if selectedObject is None:
        return None
    
    return selectedObject

#apply transform for rotation and scale.
def ApplyTransforms():
    bpy.ops.object.transform_apply(rotation=True, scale=True)
    
#centrera pivot till meshens/objektets mitt.
def CenterOrigin():
    bpy.ops.object.origin_set(type="ORIGIN_CENTER_OF_VOLUME")
    
#center object to worldSpace 0,0,0    
def CenterObject():
    selectedObject = bpy.context.active_object
    selectedObject.location = (0,0,0)

#put pivot bottom center on object.    
def CenterBottomOrigin():
    selectedObject = bpy.context.active_object
    boundingBox = selectedObject.bound_box
    zValues = []
    xValues = []
    yValues = []
    
    for point in boundingBox:
        xValues.append(point[0])
        yValues.append(point[1])
        zValues.append(point[2])
        
    minX = min(xValues)
    maxX = max(xValues)
    minY = min(yValues)
    maxY = max(yValues)
    centerX = (minX + maxX) / 2
    centerY = (minY + maxY) / 2
    lowestZ = min(zValues)
    #print([float(value) for value in point])
    #print(lowestZ)
    bottomCenter = (centerX, centerY, lowestZ)
    bpy.context.scene.cursor.location = bottomCenter
    bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
    #print(bottomCenter)
    
#camera gameView
def CreateGameCamera():
    selectedObject = bpy.context.active_object
    targetLocation = selectedObject.location
    
    cameraData = bpy.data.cameras.new("GameCamera")
    cameraObject = bpy.data.objects.new("GameCamera", cameraData)
    
    bpy.context.collection.objects.link(cameraObject)
    
    cameraData.angle = math.radians(60)
    cameraObject.location = (targetLocation.x + 8.0, targetLocation.y + -8.0, targetLocation.z + 12.0)
    direction = targetLocation - cameraObject.location
    cameraObject.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()
    
    bpy.context.scene.camera = cameraObject
    
#View from GameCamera
def ViewGameCamera():
    cameraObject = bpy.data.objects.get("GameCamera")
    
    if cameraObject is None:
        print("GameCamera does not exist")
        return
    
    bpy.context.scene.camera = cameraObject
    
    for area in bpy.context.screen.areas:
        if area.type == "VIEW_3D":
            
            for region in area.regions:
                if region.type == "WINDOW":
                    
                    with bpy.context.temp_override(area=area, region=region):
                        bpy.ops.view3d.view_camera()
                
                    return
    
#--------->EXPORT-SETTINGS

def ExportGameFBX(filepath):
    bpy.ops.export_scene.fbx(
    filepath=filepath,
    use_selection=True,
    global_scale=1.0,
    apply_unit_scale=True,
    axis_forward="Z",
    axis_up="Y",
    use_space_transform=True,
    bake_space_transform=True
    )
    
def ValidateObject():
    selectedObject = bpy.context.active_object
    
    isValid=True
    errors=[]
    
    if tuple(selectedObject.scale) !=(1.0, 1.0, 1.0):
        errors.append("Scale is not applied")
        isValid=False
        
    if tuple(selectedObject.rotation_euler) != (0.0, 0.0, 0.0):
        errors.append("Rotation is not applied")
        isValid=False

    if tuple(selectedObject.location) != (0.0, 0.0, 0.0):
        errors.append("Object is not centered")
        isValid=False
        
    return isValid, errors
    
#--------->OPERATORS

#create a game camera.
class CreateGameCameraOperator(bpy.types.Operator):
    bl_label = "Create Game Camera"
    bl_idname = "object.create_game_camera"
    
    def execute(self, context):
        selectedObject = GetSelectedObject()

        if selectedObject is None:
            self.report({"WARNING"}, "Please select a mesh first")
            return {"CANCELLED"}
        
        CreateGameCamera()
        return {"FINISHED"}
    
#view from game camera.
class ViewGameCameraOperator(bpy.types.Operator):
    bl_label = "View Game Camera"
    bl_idname = "object.view_game_camera"

    def execute(self, context):
        ViewGameCamera()
        return{"FINISHED"}
    
#apply transform for rotation and scale.
class ApplyTransformOperator(bpy.types.Operator):
    bl_label = "Apply Scale & Rotation"
    bl_idname = "object.apply_transform"
    def execute(self, context):
        selectedObject = GetSelectedObject()

        if selectedObject is None:
            self.report({"WARNING"}, "Please select a mesh first")
            return {"CANCELLED"}
        
        ApplyTransforms()
        return{"FINISHED"}
    
#centrera pivot till objektets mitt.
class CenterOriginOperator(bpy.types.Operator):
    bl_label = "Center Origin"
    bl_idname = "object.center_origin"
    def execute(self, context):
        selectedObject = GetSelectedObject()

        if selectedObject is None:
            self.report({"WARNING"}, "Please select a mesh first")
            return {"CANCELLED"}
        
        CenterOrigin()   
        return{"FINISHED"}
    
#put pivot bottom center on object.    
class CenterBottomOriginOperator(bpy.types.Operator):
    bl_label= "BottomCenter Origin"
    bl_idname= "object.center_bottom_object"
    def execute(self, context):
        selectedObject = GetSelectedObject()

        if selectedObject is None:
            self.report({"WARNING"}, "Please select a mesh first")
            return {"CANCELLED"}
        
        CenterBottomOrigin()
        return{"FINISHED"}

#centrera objektet till 0,0,0 worldSpace.    
class CenterObjectOperator(bpy.types.Operator):
    bl_label= "Center Object"
    bl_idname = "object.center_object"
    def execute(self, context):
        selectedObject = GetSelectedObject()

        if selectedObject is None:
            self.report({"WARNING"}, "Please select a mesh first")
            return {"CANCELLED"}
        
        CenterObject()
        return{"FINISHED"}
    
    
#--------->EXPORT-OPERATORS    
class ExportGameFBXOperator(bpy.types.Operator):
    bl_label = "Export with Mr.Preppy"
    bl_idname = "object.export_preppy"

    filepath: StringProperty(subtype="FILE_PATH")

    filter_glob: StringProperty(default="*.fbx", options={"HIDDEN"})

    def invoke(self, context, event):
        selectedObject = GetSelectedObject()

        if selectedObject is None:
            self.report({"WARNING"}, "Please select a mesh first")
            return {"CANCELLED"}
        
        objectName = selectedObject.name

        if not objectName.startswith("SM_"):
            objectName = "SM_" + objectName

        exportDirectory = bpy.path.abspath("//")

        self.filepath = os.path.join(exportDirectory, objectName + ".fbx")

        context.window_manager.fileselect_add(self)
        return {"RUNNING_MODAL"}

    def execute(self, context):
        isValid, errors = ValidateObject()
        
        if isValid:
            ExportGameFBX(self.filepath)
            self.report({"INFO"}, "Export successful")
            return {"FINISHED"}
        
        errorMessage = "Export blocked: " + " | ".join(errors)
        self.report({"ERROR"}, errorMessage)
        
        return{"CANCELLED"}
    
#------>UI-PANEL
    
#skapa en panel
class ObjectPrepPanel(bpy.types.Panel):
    bl_label = "Mr.Preppy"
    bl_space_type = "VIEW_3D"
    bl_region_type = "UI"
    bl_category = "Mr.Preppy"
    #lägg till knappar för funktionerna.
    def draw(self, context):
        layout = self.layout
        layout.operator("object.apply_transform")
        layout.operator("object.center_origin")
        layout.operator("object.center_bottom_object")
        layout.operator("object.center_object")
        layout.operator("object.create_game_camera")
        layout.operator("object.view_game_camera")
        layout.operator("object.export_preppy")

       
#----------->REGISTRATION
     
classes = (
    ApplyTransformOperator,
    CenterOriginOperator,
    CenterObjectOperator,
    CenterBottomOriginOperator,
    ObjectPrepPanel,
    ExportGameFBXOperator,
    CreateGameCameraOperator,
    ViewGameCameraOperator
)

def register():
    for cls in classes:
        bpy.utils.register_class(cls)
    
def unregister():
    for cls in reversed(classes):
        bpy.utils.unregister_class(cls)
        
if __name__ == "__main__":
    register()
    
    
#Vilken units ska vi standardisera för export från Blender?
#Vilken axis orientation ska vi standardisera vid export från Blender?
#Ser GameCamera korrekt ut?
#Behöver meshes vara joinade innan export?
