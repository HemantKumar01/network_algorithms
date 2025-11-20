# program to classify the ips into some weird classes
# Author: No one
# Date 30-10-2005

iter = True

ips = list()

def isvalidIP(ip: str) -> bool:
    valid = (len(ip) > 0) and (len(ip.split('.')) == 4)
    if not valid: return False
    for num in ip.split('.'):
        n = int(num)
        if n not in range(0, 256):
            return False
    return True

while iter:
    ip = input("");
    if isvalidIP(ip):
        ips.append(ip);
    else:
        break

print("Input ips: ", ips)

def isprivate(iplist: list) -> bool:
    if iplist[0] == 10: return True
    if iplist[0] == 172 and iplist[1] in range(16, 32): return True
    if iplist[0] == 192 and iplist[1] == 168: return True
    return False

for ip in ips:
    iplist = ip.split('.')
    iplist = [int(num) for num in iplist]
    ispriv = "Private" if isprivate(iplist) else "Public"
    cls = "N/A"
    if iplist[0] == 127:
        print(f"{ip} -> Reserved for lo")
        continue
    if iplist[0] in range(1, 127):
        cls = "A"
    elif iplist[0] in range(128, 192):
        cls = "B"
    elif iplist[0] in range(192, 224):
        cls = "C"
    elif iplist[0] in range(224, 240):
        cls = "D"
    
    print(f"{ip} -> Class {cls}, {ispriv}")



