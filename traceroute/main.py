from scapy.all import IP, UDP, sr1
import time
import sys


def traceroute(dst, ttl=30, timeout=10, packet_size=5, pings_per_hop=1, delay_between_pings=0, output_file=None):

    total_sent = 0
    total_lost = 0
    output_lines = []
    
    # Header information
    header = f"Traceroute to {dst}, {ttl} hops max, {packet_size} byte packets, {pings_per_hop} pings per hop"
    print(header)
    if output_file:
        output_lines.append(header)
    
    for i in range(1, ttl + 1):
        hop_rtts = []
        hop_replies = []
        hop_lost = 0
        
        for ping_num in range(pings_per_hop):
            payload = "A" * max(0, packet_size - 28)  # Ensure non-negative payload size
            pkt = IP(dst=dst, ttl=i) / UDP(dport=33434 + ping_num) / payload
            
            total_sent += 1

            start_time = time.time()
            reply = sr1(pkt, verbose=0, timeout=timeout)        
            end_time = time.time()

            rtt = (end_time - start_time) * 1000  

            if reply is None:
                # No reply timeout
                total_lost += 1
                hop_lost += 1
                hop_rtts.append(None)
                hop_replies.append(None)
            else:
                hop_rtts.append(rtt)
                hop_replies.append(reply)
            
            if ping_num < pings_per_hop - 1:
                time.sleep(delay_between_pings)
        
        packet_loss = (total_lost / total_sent) * 100
        hop_packet_loss = (hop_lost / pings_per_hop) * 100
        
        if hop_lost == pings_per_hop:
            output_line = f"{i:<5} * * * (all {pings_per_hop} pings timeout after {timeout}s) - Hop Loss: {hop_packet_loss:.1f}%, Total Loss: {packet_loss:.1f}%"
        else:
            successful_reply = next((reply for reply in hop_replies if reply is not None), None)
            successful_rtts = [rtt for rtt in hop_rtts if rtt is not None]
            
            if successful_reply:
                avg_rtt = sum(successful_rtts) / len(successful_rtts) if successful_rtts else 0
                min_rtt = min(successful_rtts) if successful_rtts else 0
                max_rtt = max(successful_rtts) if successful_rtts else 0
                
                rtt_display = " ".join([f"{rtt:6.2f}ms" if rtt is not None else "*" for rtt in hop_rtts])
                
                if successful_reply.type == 3:
                    output_line = f"{i:<5} {successful_reply.src:<20} {rtt_display} (destination reached) - Avg: {avg_rtt:.2f}ms, Min: {min_rtt:.2f}ms, Max: {max_rtt:.2f}ms - Hop Loss: {hop_packet_loss:.1f}%, Total Loss: {packet_loss:.1f}%"
                    print(output_line)
                    if output_file:
                        output_lines.append(output_line)
                    break
                else:
                    output_line = f"{i:<5} {successful_reply.src:<20} {rtt_display} - Avg: {avg_rtt:<6.2f}ms,  Min: {min_rtt:<5.2f}ms, Max: {max_rtt:<5.2f}ms - Hop Loss: {hop_packet_loss:<5.1f}%, Total Loss: {packet_loss:<5.1f}%"
        
        print(output_line)
        if output_file:
            output_lines.append(output_line)
    
    if output_file:
        try:
            with open(output_file, 'w') as f:
                f.write('\n'.join(output_lines))
            print(f"\nOutput saved to: {output_file}")
        except IOError as e:
            print(f"\nError saving to file {output_file}: {e}")


traceroute("google.com", ttl=10, pings_per_hop=1)
