def lys_og_kamera(sted, maal, brenn_grader, bx, by, prover=96, sol=(0.55, 0.62, -0.62), solf='#ffe0b0', sols=4.2, himmel=('#9cc4e8', '#e9e2cf', 0.75), uskarp=0.0, eksp=0.0):
    S = bpy.context.scene; S.render.engine = 'CYCLES'; C = S.cycles; P = bpy.context.preferences.addons['cycles'].preferences
    for slag in ('OPTIX', 'CUDA'):
        try: P.compute_device_type = slag; break
        except TypeError: pass
    P.get_devices()
    for d in P.devices: d.use = d.type != 'CPU'
    C.device = 'GPU'; C.samples = prover; C.use_denoising = True; C.adaptive_threshold = 0.02; C.max_bounces = 8; C.transparent_max_bounces = 12
    S.render.resolution_x, S.render.resolution_y = bx, by; S.view_settings.view_transform = 'AgX'; S.view_settings.exposure = eksp
    try: S.view_settings.look = 'AgX - Medium High Contrast'
    except TypeError: pass
    l = bpy.data.lights.new('sol', 'SUN'); l.energy = sols; l.angle = 0.03; l.color = srgb(solf)[:3]; o = bpy.data.objects.new('sol', l); o.rotation_euler = Vector(sol).to_track_quat('-Z', 'Y').to_euler(); S.collection.objects.link(o)
    w = bpy.data.worlds.new('himmel'); S.world = w; w.use_nodes = True; t = w.node_tree; t.nodes.clear(); u = t.nodes.new('ShaderNodeOutputWorld'); b = t.nodes.new('ShaderNodeBackground'); r = t.nodes.new('ShaderNodeValToRGB'); q = t.nodes.new('ShaderNodeSeparateXYZ'); k = t.nodes.new('ShaderNodeTexCoord'); t.links.new(k.outputs['Generated'], q.inputs[0]); t.links.new(q.outputs[2], r.inputs[0]); t.links.new(r.outputs[0], b.inputs[0]); t.links.new(b.outputs[0], u.inputs[0]); r.color_ramp.elements[0].color = srgb(himmel[1]); r.color_ramp.elements[1].color = srgb(himmel[0]); r.color_ramp.elements[1].position = 0.6; b.inputs[1].default_value = himmel[2]
    c = bpy.data.cameras.new('kamera'); c.angle = math.radians(brenn_grader); c.clip_end = 500; o = bpy.data.objects.new('kamera', c); o.location = sted; o.rotation_euler = (Vector(maal) - Vector(sted)).to_track_quat('-Z', 'Y').to_euler(); S.collection.objects.link(o); S.camera = o
    if uskarp: c.dof.use_dof = True; c.dof.focus_distance = (Vector(maal) - Vector(sted)).length; c.dof.aperture_fstop = uskarp
