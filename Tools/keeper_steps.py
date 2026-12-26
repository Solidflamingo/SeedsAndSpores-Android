from attack_foley import request
for name, prompt in [
    ('BootEarth','One single close running leather boot footfall landing firmly on packed garden dirt, low round earthy thump with a tiny grainy crunch, short and dry, only one step'),
    ('BootGrass','One single close running boot landing on springy grass, compact distinct foot thud with a very brief crisp grass rustle, only one step')]:
    request((name+'Take',prompt))
