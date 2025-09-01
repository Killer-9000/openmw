Custom Shader Effects
#####################

OpenMW leverages the `NiStringExtraData` node to inject special shader flags and effects.
This node must have the prefix `omw:data` and have a valid JSON object that follows.

.. note::

    This is a new feature to inject OpenMW-specific shader effects. By default,
    the shader effects will propagate to all of a node's children.
    Other propagation modes and effects will come with future releases.


Soft Effect
-----------

This effect softens the intersection of alpha-blended planes with other opaque
geometry. This effect is automatically applied to all particle systems, but can
be applied to any mesh or node. This is useful when layering many alpha-blended
planes for various effects like steam over a hotspring or low hanging fog for
dungeons.

To use this feature the :ref:`soft particles` setting must be enabled.
This setting can either be activated in the OpenMW launcher or changed in `settings.cfg`:

.. code-block:: ini
    :caption: settings.cfg

    [Shaders]
    soft particles = true

Variables.

+--------------+--------------------------------------------------------------------------------------------------------+---------+---------+
| Name         | Description                                                                                            | Type    | Default |
+==============+========================================================================================================+=========+=========+
| size         | Scaling ratio. Larger values will make a softer fade effect. Larger geometry requires higher values.   | integer | 45      |
+--------------+--------------------------------------------------------------------------------------------------------+---------+---------+
| falloff      | Fades away geometry as camera gets closer. Geometry full fades when parallel to camera.                | boolean | false   |
+--------------+--------------------------------------------------------------------------------------------------------+---------+---------+
| falloffDepth | The units at which geometry starts to fade.                                                            | float   | 300     |
+--------------+--------------------------------------------------------------------------------------------------------+---------+---------+

Example usage.

::

    omw:data {
        "shader" : {
            "soft_effect" : {
                "size": 250,
                "falloff" : false,
                "falloffDepth": 5,
            }
        }
    }

Distortion
----------

This effect is used to imitate effects such as refraction and heat distortion. A common use case is to assign a normal map to the
diffuse slot to a material and add UV scrolling. The red and green channels of the texture are used to offset the final scene texture.
Blue and alpha channels are ignored.

To use this feature the :ref:`post processing <Post Processing>` setting must be enabled.
This setting can either be activated in the OpenMW launcher, in-game, or changed in `settings.cfg`:

.. code-block:: ini
    :caption: settings.cfg

    [Post Processing]
    enabled = true

Variables.

+---------+--------------------------------------------------------------------------------------------------------+---------+---------+
| Name    | Description                                                                                            | Type    | Default |
+=========+========================================================================================================+=========+=========+
| strength| The strength of the distortion effect. Scales linearly.                                                | float   | 0.1     |
+---------+--------------------------------------------------------------------------------------------------------+---------+---------+

Example usage.

::

    omw:data {
        "shader" : {
            "distortion" : {
                "strength": 0.12,
            }
        }
    }

Flow Map
--------

+-----------------+
| Supported Nodes |
+-----------------+
| NiTriShape      |
+-----------------+
| NiTriStrips     |
+-----------------+

This effect allows textured geometry to be animated and distorted using flow map textures. This can be useful for simulating
flowing liquids or magical effects. UV maps are distorted according to the flow map texture. They are then blended with
another phase of the same UV at a different time offset. Flow maps can only be applied to geometry nodes, such as `NiTriShape`,
and affects the diffuse, normal, and specular maps.

Variables.

+---------+--------------------------------------------------------------------------------------------------------+---------+---------+
| Name    | Description                                                                                            | Type    | Default |
+---------+--------------------------------------------------------------------------------------------------------+---------+---------+
| strength| The strength of the flow map UV distortion. Scales linearly.                                           | float   | 1       |
+---------+--------------------------------------------------------------------------------------------------------+---------+---------+
| speed   | The speed of the flow map, affects both the UV distortion and the phase change.                        | float   | 1       |
+---------+--------------------------------------------------------------------------------------------------------+---------+---------+
| offset  | The time offset of the flow map. Controls where the animation starts.                                  | float   | 0       |
+---------+--------------------------------------------------------------------------------------------------------+---------+---------+
| jump    | Controls the UV offset applied with each phase shift, along the x and y axis.                          | vec2f   | [0, 0]  |
+---------+--------------------------------------------------------------------------------------------------------+---------+---------+

The flow map requires a texture and UV set to use. The red and green channels of the flow map texture are the flow directions
in x and y respectively, the blue channel is used to offset the phase change, hiding repetition. The texture path and UV set
are defined in a JSON object with the name `texture`.

+---------+--------------------------------------------------------------------------------------------------------+---------+---------+
| Name    | Description                                                                                            | Type    | Default |
+---------+--------------------------------------------------------------------------------------------------------+---------+---------+
| path    | Path to the flow map texture in the VFS. This is required.                                             | string  | nullptr |
+---------+--------------------------------------------------------------------------------------------------------+---------+---------+
| uvSet   | ID of the UV set to use for the flow map texture.                                                      | int     | 0       |
+---------+--------------------------------------------------------------------------------------------------------+---------+---------+

Example usage.

::

    omw:data {
        "shader" : {
            "flowmap" : {
                "strength": 0.5,
                "speed": 1.0,
                "offset": 0.0,
                "jump": [0.25, 0.24],
                "texture": {
                    "path" : "flowmap.tga",
                    "uvSet": 1
                }
            }
        }
    }
