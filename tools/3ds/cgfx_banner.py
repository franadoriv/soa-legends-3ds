#!/usr/bin/env python3
"""The banner's glTF scene (banner.py) as the CGFX model the HOME Menu draws, through pycgfx's converter, with what
glTF cannot say, from banner.json beside the scene:

  - each picture's texture format (pycgfx would make every one RGBA4);
  - the materials' colour stages: a lit material is its texture times (the light's diffuse part + an ambient floor),
    an unlit one (the logo) its texture as it is; no specular part;
  - the light's direction;
  - the billboards: bones that turn to face the camera (mode ScreenViewpoint), so that the HOME Menu's turning of the
    model about its vertical axis does not turn them;
  - the animation's keys thinned: a key that the straight line between its neighbours gives within a small error is
    dropped, and a curve that does not change is stored as its one value;
  - each texture's pixels at a multiple of 128 bytes from the file's start (pycgfx aligns them to 16; the HOME Menu
    froze on a banner whose textures were not, though that one also scaled a node to 0).

    python3 tools/3ds/cgfx_banner.py SCENE.gltf OUT.cgfx --pycgfx FOLDER

Needs pycgfx (its main.py and cgfx/ in FOLDER), gltflib and Pillow; cia.py makes a virtual environment for them.
"""
import argparse
import json
import sys
from io import BytesIO
from pathlib import Path

LIMIT = 0x80000  # the HOME Menu takes CGFX files of at most 512 KB
TEXTURE_ALIGN = 128
TOLERANCE = {"pos": 0.002, "rot": 0.0015, "scale": 0.0005}  # units, radians


def thin(keys, tolerance):
    """The keys a linear curve needs to stay within TOLERANCE of all of them."""
    out, i = [keys[0]], 0
    while i < len(keys) - 1:
        j = i + 1
        while j + 1 < len(keys):
            a, b = keys[i], keys[j + 1]
            if all(abs(a.value + (b.value - a.value) * (keys[k].frame - a.frame) / (b.frame - a.frame) - keys[k].value)
                   <= tolerance for k in range(i + 1, j + 1)):
                j += 1
            else:
                break
        out.append(keys[j])
        i = j
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("scene", help="banner.gltf (banner.json beside it)")
    parser.add_argument("out", help="the CGFX file")
    parser.add_argument("--pycgfx", required=True, help="pycgfx's folder")
    args = parser.parse_args()
    sys.path.insert(0, str(Path(args.pycgfx).resolve()))
    import gltflib
    from PIL import Image
    import main as pycgfx
    from cgfx import swizzler
    from cgfx.canm import FloatAnimationCurve
    from cgfx.mtob import ConstantColorSource
    from cgfx.shared import ColorFloat, StringTable, Vector3
    from cgfx.sobj import BillboardMode
    from cgfx.txob import TextureFormat

    class ImageTable(StringTable):
        """pycgfx's table of the IMAG block (textures, vertex and index buffers), with the textures' pixels placed at
        multiples of TEXTURE_ALIGN bytes from the file's start, the rest at multiples of 16 as before."""
        aligned = set()

        def prepare(self, offset):
            self.offset, place = offset, 0
            for blob in self.table:
                step = TEXTURE_ALIGN if blob in self.aligned else 16
                place += -(offset + place) % step
                self.table[blob] = place
                place += len(blob)
            self.total = place
            self.padding = -(offset + self.total) % 16
            self.total += self.padding
            return offset + self.total

        def write(self):
            out = bytearray(self.total)
            for blob, place in self.table.items():
                out[place:place + len(blob)] = blob
            return bytes(out)

    def write(cgfx):
        """pycgfx's write, with ImageTable for the IMAG block."""
        ImageTable.aligned = {StringTable.correct(cgfx.data.textures[n].pixel_based_image.data)
                              for n in cgfx.data.textures}
        strings, imag = StringTable(), ImageTable()
        offset = strings.prepare(cgfx.prepare(0, strings, imag))
        cgfx.data.section_size = offset - cgfx.data.offset
        if not imag.empty():
            cgfx.header.nr_blocks = 2
            offset += 8
        offset = imag.prepare(offset)
        cgfx.header.file_size = offset
        data = cgfx.write(strings, imag) + strings.write()
        if not imag.empty():
            data += b"IMAG" + imag.size().to_bytes(4, "little") + imag.write()
        if len(data) != offset:
            sys.exit("the CGFX file came out %d bytes, its header says %d" % (len(data), offset))
        return data

    scene = Path(args.scene)
    side = json.loads(scene.with_name("banner.json").read_text(encoding="ascii"))

    def get_texture(cgfx, gltf, image_id, normal=False):
        image = gltf.model.images[image_id]
        name = image.name or image.uri
        if name in cgfx.data.textures:
            return cgfx.data.textures[name]
        im = Image.open(BytesIO(gltf.get_resource(image.uri).data)).convert("RGBA")
        if im.width > 256 or im.height > 256:
            sys.exit("%s: %dx%d, more than 256 a side" % (name, im.width, im.height))
        txob = swizzler.to_txob(im.transpose(Image.Transpose.FLIP_TOP_BOTTOM), TextureFormat[side["formats"][name]])
        txob.name = name
        cgfx.data.textures.add(name, txob)
        return txob

    pycgfx.gltf_get_texture = get_texture
    gltf = gltflib.GLTF.load(str(scene), load_file_resources=True)
    cgfx = pycgfx.convert_gltf(gltf)

    model = cgfx.data.models["COMMON"]
    for name in model.materials:
        material = model.materials[name]
        stages = material.fragment_shader.texture_combiners
        for stage in stages:  # each stage: the stage before, as it is
            stage.src_rgb, stage.src_alpha, stage.combine_rgb, stage.combine_alpha = 0xFFF, 0xFFF, 0, 0
            stage.constant = ConstantColorSource.Constant0
        if name in side["lit"]:
            floor = side["ambient"]
            material.material_color.constant[1] = ColorFloat(floor, floor, floor, 1)
            # light = the diffuse light + the floor; colour = texture x light; alpha = the texture's
            stages[0].src_rgb, stages[0].combine_rgb, stages[0].constant = 0x0E1, 2, ConstantColorSource.Constant1
            stages[0].src_alpha = 0x003
            stages[1].src_rgb, stages[1].combine_rgb = 0x0F3, 1
        else:
            stages[0].src_rgb = stages[0].src_alpha = 0x003
    light = cgfx.data.lights["TheLight"]
    light.position_or_direction = Vector3(*side["light"])
    for name in side.get("billboards", []):
        model.skeleton.bones[name].billboard_mode = BillboardMode.ScreenViewpoint

    kept = total = constant = 0
    for animation in [cgfx.data.skeletal_animations[n] for n in cgfx.data.skeletal_animations]:
        for bone_name in animation.member_animations_data:
            bone = animation.member_animations_data[bone_name]
            for part in ("scale", "rot", "pos"):
                for axis in "xyz":
                    curve = getattr(bone, "%s_%s" % (part, axis), None)
                    if not isinstance(curve, FloatAnimationCurve):
                        continue
                    segment = curve.segments[0]
                    total += len(segment.keys)
                    values = [k.value for k in segment.keys]
                    if max(values) - min(values) <= TOLERANCE[part]:
                        setattr(bone, "%s_%s" % (part, axis), float(values[0]))
                        constant += 1
                        continue
                    segment.keys = thin(segment.keys, TOLERANCE[part])
                    kept += len(segment.keys)

    data = write(cgfx)
    Path(args.out).write_bytes(data)
    textures = sum(len(cgfx.data.textures[n].pixel_based_image.data) for n in cgfx.data.textures)
    billboards = [n for n in model.skeleton.bones if model.skeleton.bones[n].billboard_mode != BillboardMode.Off]
    print("%s: %d bytes (%.0f%% of the HOME Menu's limit); textures %d KB; animation keys %d of %d kept, %d curves "
          "constant; billboards: %s" % (args.out, len(data), 100 * len(data) / LIMIT, textures // 1024, kept, total,
                                        constant, ", ".join(billboards) or "none"))
    if len(data) > LIMIT:
        sys.exit("too large for the HOME Menu")


if __name__ == "__main__":
    main()
