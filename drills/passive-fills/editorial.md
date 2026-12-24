Work with your **total** fill after each trade, not with each fill. The volume traded at your price, minus the queue, is how much has reached you. Keep it between 0 and your quantity. After the first trade below your price, the total is your whole quantity. The differences between the totals are the fills.

A plain loop is just as good an answer in an interview, and it's easier to extend. With many orders, compile it or write it in C++.

**What does this still get wrong?**

- Some orders ahead of you do cancel, so real fills come sooner. With order-by-order data, you can follow the exact queue. Without it, a common guess is to spread cancellations evenly over the queue.
- Your order wasn't really there. It might have changed what others did, and the shares that you bought would have gone to someone else.
- It takes time for your order to arrive, and for a cancel to work. Use the queue at the time the order would have arrived, not when you decided.

Notice which fills are certain: the ones where the price goes straight through you. Those are the ones that lose money at once.

**Say it aloud:** "I'd rather assume the back of the queue. If the strategy only works with a fill at the first touch, it doesn't work."
