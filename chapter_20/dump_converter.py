def main(dump_str: str):
    for i in range(0, int(len(dump_str) / 2)):
        byte = dump_str[(i * 2) : (i * 2) + 2] 
        # print(dump_str[(i * 2) : (i * 2) + 2])
        bits = int(byte, 16)
        is_valid = (bits & 0b1000_0000) >> 7
        PFN = bits & 0b0111_1111
        print(f"Page entry #{i}:")
        print(f"Byte value: {bits}")
        print(f"Valid: {is_valid}")
        print(f"Next PFN: {PFN}")
        print("--------------------")
    return dump_str


# dump_str = "83fee0da7fd47febbe9ed5ade4ac90d692d8c1f89fe1ede9a1e8c7c2a9d1dbff"
dump_str = "7f7f7f7f7f847f7f7f7f977fbd7f7ff47f7f7f7f7f7f7f7f7f7f7f7f7f7f9c7f"
# dump_str = "0e02171b1c1a1b1c100c1508191a1b121d110d141e1c1802120f131a07160306"
main(dump_str)