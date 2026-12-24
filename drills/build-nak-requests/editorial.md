Holes are the gaps between neighbours, with `next` as a wall at one end and `end` at the other. The final hole is easy to forget, and it's the one a heartbeat reveals.

Both limits exist in real protocols. One retransmitted packet can only hold so many messages, and a receiver that has fallen far behind mustn't flood the sender. After a very large gap it's better to load a snapshot than to ask for everything.

A NAK is the opposite of TCP's approach. TCP's receiver acknowledges what arrived. With multicast, thousands of receivers would each send acknowledgements for every packet, and overwhelm the sender. This is called **ACK implosion**. With NAKs, silence means all is well.
