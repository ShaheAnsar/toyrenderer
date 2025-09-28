import yaml as y
import sys
import click
import re


@click.command()
@click.option("--yaml", help="YAML info file for shader")
@click.option("--shader", help="Shader file to generate from")
@click.option("--dry", default = True, help="Dry run and output to stdout")
def shader_gen(yaml, shader, dry):
    fyaml = open(yaml)
    fshader = open(shader)
    shader_code = fshader.read()
    info = y.safe_load(fyaml)
    append_code = "/* Input Variables */\n"
    for inp in info["input"]:
        if len(inp.keys()) > 1:
            print("WARN: input has more than one key!")
            print(f"{inp}")
        name = list(inp.keys())[0]
        _type = inp[name]["type"]
        _loc = inp[name]["location"]
        gen_str = f"layout(location={_loc}) in {_type} {name};\n"
        append_code += gen_str

    append_code += "\n\n/*Output Variables*/\n"

    for out in info["output"]:
        if len(out.keys()) > 1:
            print("WARN: more than one key for name of output variable")
            print(out)
        name = list(out.keys())[0]
        _type = out[name]["type"]
        _loc = out[name]["location"]
        gen_str=  f"layout(location={_loc}) out {_type} {name};\n"
        append_code += gen_str
    
    append_code += "\n\n/* Textures */\n\n"
    for tex in info["textures"]:
        if len(tex.keys()) != 1:
            print("WARN: Keys in tex is not 1 in len")
            print(tex)
        name = list(tex.keys())[0]
        _loc = tex[name]["binding"]
        _type = tex[name]["type"]
        _desc = tex[name]["desc"] if "desc" in tex[name] else ""
        gen_str = f"layout(binding={_loc}) uniform {_type} {name};// {_desc}\n"
        append_code += gen_str

    append_code += "\n\n/* Uniform Buffers */\n\n"
    for buffer in info["uniform_buffers"]:
        if len(buffer.keys()) > 1:
            print("WANR: more than one key for uniform buffer!")
            print(buffer)
        name = list(buffer.keys())[0]
        _type = buffer[name]["type"]
        _loc = buffer[name]["binding"]
        _desc = ""
        if "desc" in buffer[name]:
            _desc = buffer[name]["desc"]
        gen_str = f"/* {_desc} */\n"
        gen_str+= f"struct {_type}" + "{\n"
        #gen_str+= f"layout(std140, location = {_loc}) uniform {name}" + " { \n"
        for var in info["buffer_types"][_type]:
            if len(var.keys()) > 1:
                print("WARN: Variable has too many keys!")
                print(f"var")
            _name = list(var.keys())[0]
            __type = var[_name]["type"]
            __desc = var[_name]["desc"] if "desc" in var[_name] else ""
            gen_str2 = f"   {__type} {_name}; // {__desc}\n"
            gen_str += gen_str2
        gen_str += "};\n"
        gen_str+= f"layout(std140, binding = {_loc}) uniform {name}_block {{{_type} {name};}};\n"
        append_code += gen_str
    match = re.search(r"\s*#version\s+\d+\s+core", shader_code)
    new_shader_code = shader_code[:match.end()] + "\n" + append_code + shader_code[match.end():]
    if dry: 
        print(new_shader_code)
    else:
        new_file = shader.split(".")
        new_file[-1] = "gen." + new_file[-1][1:] # Get rid of the "p" standing for prototype
        new_file = ".".join(new_file)
        print(f"Writing to {new_file}...")
        f = open(f"{new_file}", "w")
        f.write(new_shader_code)


if __name__ == "__main__":
    shader_gen()
