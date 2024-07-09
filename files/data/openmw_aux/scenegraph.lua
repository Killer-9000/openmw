local sg = require('openmw.scenegraph')

---
-- `openmw_aux.scenegraph` defines utility functions for the scenegraph module.
-- Implementation can be found in `resources/vfs/openmw_aux/scenegraph.lua`.
-- @module scenegraph
-- @usage local scenegraph = require('openmw_aux.scenegraph')
local scenegraph = {}

---
-- Traverses a node and all of its children recursively and calls a callback function on every node
-- @function [parent=#scenegraph] traverse
-- @param #Node node
-- @param #function callback Call on every node
function scenegraph.traverse(node, callback)
    if node == nil then return end

    callback(node)

    if node.children then
        for _, child in ipairs(node.children) do
            callback(node)
            scenegraph.traverse(child, callback)
        end
    end
end

return scenegraph
