Package openmw.scenegraph
=============================

.. include:: version.rst

Zero latency operations
=======================

All operations in the scenegraph module follow a particular rule.
Operations must be called in a particular context for them to be visualized in the same frame.
If not, visual updates will happen on the next frame.
When zero-latency is absolutely required you may use the `onFrame` engine handler or other input handling events.
Operations done in this context will be applied immediately.

Sockets
=======

A `game object <openmw_core.html##(GameObject)>`_ has a `renderingNode <openmw_core.html##(GameObject).renderingNode>`_ field which will return a reference
to the live node in the scenegraph. For the most part this mesh is immutable on the Lua front.
The exception is through the use of a new sockets system. This allows specific parts of meshes to have direct Lua bindings. When a mesh is
loaded, supported nodes types will automatically be assigned to the `sockets <openmw_scenegraph.html##(Mesh).sockets>`_ field of the mesh.

.. note::
   Currently only switch nodes (NiSwitchNode) are added as sockets, more socket types will be added.

.. raw:: html
   :file: generated_html/openmw_scenegraph.html
