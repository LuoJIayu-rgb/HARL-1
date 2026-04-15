import os, sys

# pyd所在路径
sys.path.append(os.path.join("D:\\combatProject\\combat\\2v2\combat_env\\x64", "Release"))

module_name = "AirCombat_demo"
exec("import %s" % module_name)

from pybind11_stubgen import ModuleStubsGenerator

module = ModuleStubsGenerator(module_name)
module.parse()
module.write_setup_py = False

with open("./custom_env/%s.pyi" % module_name, "w") as fp:
    fp.write("#\n# Automatically generated file, do not edit!\n#\n\n")
    fp.write("\n".join(module.to_lines()))
