def main(virtual_address: str):
    virtual_address_int = int(virtual_address, 16)
    VPN = (virtual_address_int & 0b0111_1111_1110_0000) >> 5
    PDE_index = (virtual_address_int & 0b0111_1100_0000_0000) >> 10
    PTE_index = (virtual_address_int & 0b0000_0011_1110_0000) >> 5    
    offset = virtual_address_int & 0b0000_0000_0001_1111
    print(f"VPN: {VPN}")
    print(f"PDE_index: {PDE_index}")
    print(f"PTE_index: {PTE_index}")
    print(f"Offset: {offset}")
    


virtual_address = "0x2592"
main(virtual_address)

