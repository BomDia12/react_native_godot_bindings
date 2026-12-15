import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "extension"))

import godot_shims


class DerivedEngineHeadersTests(unittest.TestCase):
    def setUp(self):
        self.temporary_directory = tempfile.TemporaryDirectory()
        self.godot_cpp = Path(self.temporary_directory.name)
        for header in ["gen/include/godot_cpp/classes/camera3d.hpp", "gen/include/godot_cpp/classes/timer.hpp", "include/godot_cpp/variant/vector2.hpp"]:
            (self.godot_cpp / header).parent.mkdir(parents=True, exist_ok=True)
            (self.godot_cpp / header).write_text("#pragma once\n", encoding="utf-8")

    def tearDown(self):
        self.temporary_directory.cleanup()

    def test_an_engine_header_maps_to_the_godot_cpp_header_of_the_class_it_is_named_after(self):
        derived = godot_shims.derived_engine_headers(["scene/3d/camera_3d.h", "scene/main/timer.h", "core/math/vector2.h"], str(self.godot_cpp))
        self.assertEqual(
            derived,
            {
                "scene/3d/camera_3d.h": ["godot_cpp/classes/camera3d.hpp"],
                "scene/main/timer.h": ["godot_cpp/classes/timer.hpp"],
                "core/math/vector2.h": ["godot_cpp/variant/vector2.hpp"],
            },
        )

    def test_an_engine_header_without_a_godot_cpp_header_of_its_name_stays_unmapped(self):
        self.assertEqual(godot_shims.derived_engine_headers(["scene/resources/3d/primitive_meshes.h"], str(self.godot_cpp)), {})


if __name__ == "__main__":
    unittest.main()
