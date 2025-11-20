def ip_to_int(ip: str) -> int:
    nums = ip.split('.')
    nums = [int(num) for num in nums]
    ipint = nums[3] | (nums[2] << 8) | (nums[1] << 16) | (nums[0] << 24)
    return ipint

def int_to_ip(ipint: int) -> str:
    ips = [0 for i in range(4)]
    ips[0] = (ipint >> 24) & 0xFF
    ips[1] = (ipint >> 16) & 0xFF
    ips[2] = (ipint >> 8)  & 0xFF
    ips[3] = ipint & 0xFF

    ip = ""
    for idx, num in enumerate(ips):
        ip += str(num)
        if idx != 3:
            ip += "."

    return ip

def cidr_to_range(cidr: str) -> tuple[int, int, int]:
    ip, masklen = cidr.split("/")
    masklen = int(masklen)
    subnetmask = (0xFFFFFFFF << (32 - masklen)) & 0xFFFFFFFF
    nums = ip.split(".")
    nums = [int(num) for num in nums]

    ipint = ip_to_int(ip)
    ipint_s = ipint & subnetmask
    ipint_e = ipint_s + (~subnetmask & 0xFFFFFFFF)

    return (ipint_s, ipint_e, masklen)

if __name__ == "__main__":
    cidr = "192.168.10.0/28"
    ipint_s, ipint_e, masklen = cidr_to_range(cidr)

    netaddr = int_to_ip(ipint_s)
    broadaddr = int_to_ip(ipint_e)
    numdev = (1 << (32 - masklen)) - 2

    print("Network Address:", netaddr)
    print("Broadcast Address:", broadaddr)
    print("Number of Hosts:", numdev)

