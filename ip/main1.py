def ip_to_int(ip: str) -> int:
    nums = ip.split('.')
    nums = [int(num) for num in nums]
    ipint = nums[3] | (nums[2] << 8) | (nums[1] << 16) | (nums[0] << 24)
    return ipint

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

def longest_prefix_match(routes: list[dict], dest_ips: list[str]) -> dict:
    
    best_route = dict()

    for ip in dest_ips:
        # Compute the best match for the route based on the longest 
        # prefix match
        best_interface = ""
        matchlen = 0xFFFFFFFF
        ipint = ip_to_int(ip)
        for route in routes:
            iproute = route['network'].split('/')[0]
            ipintroute = ip_to_int(iproute)
            _matchlen = ipint ^ ipintroute
            print(ip, ipint, iproute, ipintroute, _matchlen, sep=" | ")
            if _matchlen < matchlen:
                matchlen = _matchlen
                best_interface = route["interface"]


        # Choose the best interface
        best_route[ip] = best_interface

    return best_route


def test_cidr_to_range():
    ipint_s, ipint_e, masklen = cidr_to_range("192.168.1.0/24")
    assert(ipint_s == 3232235776)
    assert(ipint_e == 3232236031)
    assert(masklen == 24)

routes = [
 {"network": "192.168.0.0/16", "interface": "eth0"},
 {"network": "192.168.1.0/24", "interface": "eth1"},
 {"network": "10.0.0.0/8", "interface": "eth2"},
 {"network": "0.0.0.0/0", "interface": "eth3"}
]

dest_ips = ["192.168.1.10", "192.168.2.5", "10.1.2.3",
"8.8.8.8"]

if __name__ == "__main__":
    best_route = longest_prefix_match(routes, dest_ips)
    for ip, interface in best_route.items():
        print(f"{ip} -> {interface}")
