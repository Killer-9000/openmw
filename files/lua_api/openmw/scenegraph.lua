---
-- `openmw.scenegraph` defines functions and types for scenegraph manipulation and render-to-target textures.
-- @module scenegraph
-- @usage
-- local scenegraph = require('openmw.scenegraph')
-- local util = require("openmw.util")
-- local ui = require('openmw.ui')
-- local scenegraph = require('openmw.scenegraph')
--
-- Set up a basic camera and scene
-- local rttCamera = scenegraph.camera {
-- 	fov = 75,
-- 	near = 1,
-- 	far = 1000,
-- 	resolution = util.vector2(512, 512),
-- 	clearColor = util.color.rgba(0, 0, 0, 0.5),
-- 	ambientColor = util.color.rgba(0, 0, 0, 1),
-- 	viewMatrix = util.transform.lookAt(
--                 util.vector3(-50, -50, 0),
--                 util.vector3(0, 0, 0),
--                 util.vector3(0, 0, 1)),
-- }
--
-- Add some lights and meshes to the scene
-- rttCamera.rootNode.children:add(scenegraph.light {
--                 radius = 256,
--                 diffuse = util.color.hex('ffffff'),
--                 ambient = util.color.hex('ff0000')
--             })
-- rttCamera.rootNode.children:add(scenegraph.mesh {
--                 path = "meshes\\o\\contain_chest10.nif"
--             })
-- rttCamera.rootNode.children:add(scenegraph.mesh {
--                 recordId = "furn_dwrv_steam_00",
--                 scale = util.vector3(0.3, 0.3, 0.3)
--             })
--
-- View scene on screen via a UI element
-- ui.create {
-- 	layer = 'HUD',
-- 	type = ui.TYPE.Image,
-- 	props = {
-- 		relativePosition = util.vector2(0.2, 0.2),
-- 		anchor = util.vector2(0.5, 0.5),
-- 		resource = ui.texture {
-- 			texture = rttCamera.texture
-- 		},
-- 		size = util.vector2(256, 256),
-- 	},
-- }
--
-- Update every frame if we wanted animated particle
-- systems on the dwarven steam engine
-- return {
--     engineHandlers = {
--         onFrame = function()
--             rttCamera:update()
--         end,
--     }
-- }

---
-- Light Types
-- @type LIGHT_TYPE
-- @field [parent=#LIGHT_TYPE] #number Directional
-- @field [parent=#LIGHT_TYPE] #number Point

---
-- Encapsulates a 2D texture attached to a camera
-- @type Texture2D

---
-- Node Types
-- @type NODE_TYPE
-- @field [parent=#NODE_TYPE] #number Node
-- @field [parent=#NODE_TYPE] #number Mesh
-- @field [parent=#NODE_TYPE] #number Group
-- @field [parent=#NODE_TYPE] #number Light
-- @field [parent=#NODE_TYPE] #number SwitchNode

---
-- Options passed when creating a new @{#Camera} instance
-- @type CameraOptions
-- @field [parent=#CameraOptions] #number fov Cameras field of view
-- @field [parent=#CameraOptions] #number near Cameras near plane
-- @field [parent=#CameraOptions] #number far Cameras far plane
-- @field [parent=#CameraOptions] openmw.util#Vector2 resolution Cameras viewport resolution, matches the texture resolution
-- @field [parent=#CameraOptions] openmw.util#Color clearColor Color of scene background, alpha value can be used for transparent backgrounds
-- @field [parent=#CameraOptions] openmw.util#Color ambientColor Ambient lighting applied to scene
-- @field [parent=#CameraOptions] openmw.util#Transform viewMatrix The view matrix of camera

---
-- Options passed when creating a new @{#Mesh} instance
-- @type MeshOptions
-- @field [parent=#MeshOptions] #string name Name of the node
-- @field [parent=#MeshOptions] openmw.util#Vector3 position Relative position
-- @field [parent=#MeshOptions] openmw.util#Vector3 scale Relative scale
-- @field [parent=#MeshOptions] openmw.util#Transform transform Relative transform
-- @field [parent=#MeshOptions] #string path Construct directly from a path in the VFS
-- @field [parent=#MeshOptions] #string recordId Construct from an existing record id
-- @field [parent=#MeshOptions] #any ref Construct directly from a game object

---
-- Options passed when creating a new @{#Group} instance
-- @type GroupOptions
-- @field [parent=#GroupOptions] #string name Name of the group
-- @field [parent=#GroupOptions] openmw.util#Vector3 position Relative position
-- @field [parent=#GroupOptions] openmw.util#Vector3 scale Relative scale
-- @field [parent=#GroupOptions] openmw.util#Transform transform Relative transform

---
-- Options passed when creating a new @{#Light} instance
-- @type LightOptions
-- @field [parent=#GroupOptions] #string name Name of the light
-- @field [parent=#LightOptions] #number radius Radius of the light
-- @field [parent=#LightOptions] openmw.util#Color diffuse Diffuse component
-- @field [parent=#LightOptions] openmw.util#Color ambient Ambient component
-- @field [parent=#LightOptions] openmw.util#Color specular Specular component
-- @field [parent=#LightOptions] openmw.util#Vector3 position Relative position
-- @field [parent=#LightOptions] #LIGHT_TYPE type Light Type. Only point lights can be created

---
-- A mutable list of children associated with a parent node
-- @type NodeChildren
-- Implements [iterables#List](iterables.html#List) of #Node

--- Adds a @{#Mesh} instance to a parent node
-- @function [parent=#NodeChildren] add
-- @param self
-- @param #Mesh Mesh instance to add

--- Adds a @{#Group} instance to a parent node
-- @function [parent=#NodeChildren] add
-- @param self
-- @param #Group Group instance to add

--- Adds a @{#Light} instance to a parent node
-- @function [parent=#NodeChildren] add
-- @param self
-- @param #Light Light instance to add

--- Inserts a @{#Mesh} instance to a parent node at a specific index
-- @function [parent=#NodeChildren] insert
-- @param self
-- @param #Mesh
-- @param #number index Insertion index

--- Inserts a @{#Group} instance to a parent node at a specific index
-- @function [parent=#NodeChildren] insert
-- @param self
-- @param #Group
-- @param #number index Insertion index

--- Inserts a @{#Light} instance to a parent node at a specific index
-- @function [parent=#NodeChildren] insert
-- @param self
-- @param #Light
-- @param #number index Insertion index

-- Removes a #Mesh instance from a parent node
-- @function [parent=#NodeChildren] remove
-- @param self
-- @param #Mesh Mesh to remove

-- Removes a @{#Group} instance from a parent node
-- @function [parent=#NodeChildren] remove
-- @param self
-- @param #Group Group Instance to remove

-- Removes a @{#Light} instance from a parent node
-- @function [parent=#NodeChildren] remove
-- @param self
-- @param #Light Light instance to remove

---
-- @type Node
-- @field #NODE_TYPE type Node type
-- @field #string name Node name
-- @field #Node parent Parent node
-- @field openmw.util#Box boundingBox Bounding box relative to this node

---
-- @type Mesh
-- @extends #Node
-- @field #string path The VFS path to the model file associated with the mesh
-- @field openmw.util#Vector3 position Relative position
-- @field openmw.util#Vector3 scale Relative scale
-- @field openmw.util#Transform transform Relative transform
-- @field #list<#Node> sockets Immutable list of sockets associated with the mesh. See [usage notes](#sockets) for more details
-- @usage
-- -- Finds a socket by name
-- for _, socket in pairs(mesh.sockets) do
--     if socket.name == "NightDayLabel" then
--     end
-- end

---
-- @type SwitchNode
-- @extends #Node
-- @field #number activeIndex The active index of the switch node
-- @field #number numChildren The number of children attached to the node
-- @usage
-- -- A reference to your mesh
-- local mesh = scenegraph.mesh( { recordId="object_with_switch_node" } )
-- -- If your index is known you can use the active index field directly
-- mesh.sockets[1].activeIndex = 2
--
-- -- If you don't know the index you may also search by the node name
-- -- Here we search for switch node child with name 'ON' and enable it
-- for i = 1, mesh.sockets[1].numChildren do
--     local child = mesh.sockets[1]:childAt(i)
--     if child.name == 'ON' then
--         mesh.sockets[1].activeIndex = i
--         return
--     end
-- end

---
-- Returns a readonly @{#Node} reference to a child of this switch node
-- @function [parent=#SwitchNode] getChild
-- @param self
-- @param #numbers index Index of child
-- @return #Node Light wrapper around switchnode child

---
-- @type Camera
-- @field #number fov Field of view
-- @field #number near Near plane
-- @field #number far Far plane
-- @field openmw.util#Vector2 resolution Viewport resolution, matches the texture resolution
-- @field openmw.util#Color clearColor Color of scene background, apha value can be used for transparent backgrounds
-- @field openmw.util#Color ambientColor Ambient lighting applied to scene
-- @field openmw.util#Transform viewMatrix The view matrix of camera
-- @field #Light sun The directional light associated with the camera
-- @field #Texture2D texture The texture which the camera renders to
-- @field #Group rootNode The root node of the camera, where children can be attached and removed
--

---
-- Update camera and associated scenegraph
-- Whenever you modify properties of the scenegraph associated with a camera, it must be updated.
-- As with all other properties, this must be used in the _onFrame_ engine handler for zero-latency updates.
-- @function [parent=#Camera] update

---
-- @type Group
-- @extends #Node
-- @field #NodeChildren children Mutable list of children nodes
-- @field openmw.util#Vector3 position Relative position
-- @field openmw.util#Vector3 scale Relative scale
-- @field openmw.util#Transform transform Relative transform

---
-- @type Light
-- @extends #Node
-- @field [parent=#Light] openmw.util#Color diffuse Diffuse color
-- @field [parent=#Light] openmw.util#Color ambient Ambient color
-- @field [parent=#Light] openmw.util#Color specular Specular color
-- @field [parent=#Light] openmw.util#Vector4 position Relative position

---
-- Create a new render to texture (RTT) camera
-- @function [parent=#scenegraph] camera
-- @param #CameraOptions options Create a new camera from a set of options

---
-- Creates a new mesh instance from a record, @{openmw.core#GameObject}, or directly from a path
-- @function [parent=#scenegraph] mesh
-- @param #MeshOptions options Create a new mesh from a set of options

---
-- Creates a new group node
-- @function [parent=#scenegraph] group
-- @param #GroupOptions options Create a new group from a set of options

---
-- Creates a new light
-- @function [parent=#scenegraph] light
-- @param #LightOptions options Create a new light from a set of options

return nil
