A group has 28 free bits and the Ethernet address keeps 23, so 5 are lost and 2^5 = 32 groups share each address.

That has a practical cost. If your host joins 239.192.1.2 and someone else's busy feed uses 224.64.1.2, the card's filter can't tell them apart. If the switch forwards by MAC address, your host gets both, and the kernel has to throw one away. Good address plans avoid groups that differ only in those 5 bits.

There's a similar trap one layer up. On Linux, a UDP socket bound to `INADDR_ANY` and a port receives datagrams for *any* group the host has joined on that port, not only the groups that socket joined. Bind to the group address itself, or turn off `IP_MULTICAST_ALL`.
