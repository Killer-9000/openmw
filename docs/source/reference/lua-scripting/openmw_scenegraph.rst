Package openmw.scenegraph
=============================

.. include:: version.rst

.. note::
   All operations in the scenegraph module follow a particular rule.
   Operations *must* be called in a particular context for them to be visualized in the same frame.
   If not, visual updates will not happen on the next frame.
   When zero-latency is absolutely required you may use the `onFrame` engine handler or other input handling events.
   Operations done in this context will be applied immediately.

.. raw:: html
   :file: generated_html/openmw_scenegraph.html
