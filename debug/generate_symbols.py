import sys

print("#include \"core/debug.h\"")
print()
print("Symbol symbols[] = {")

for line in sys.stdin:
	parts = line.strip().split()
	if len(parts) < 3: continue
    
	addr = parts[0]
	typ = parts[1]
	name = parts[2:]
	name = ' '.join(name)
	# addr, typ, name = parts

	# Only include text symbols (functions)
	if typ.upper() == 'T' or typ.upper() == 'W':
		print(f"    {{0x{addr}, \"{name}\"}},")

print("};")
print()
print("int NUM_SYMBOLS = sizeof(symbols)/sizeof(Symbol);")
