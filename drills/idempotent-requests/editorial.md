"Exactly once" delivery isn't something a network can offer: if the reply is lost, the sender can't know what happened. What you can build is **at-least-once delivery with idempotent handling**, and the effect is the same as once.

- **Key by client and id.** Two clients can both have a request number 1.
- **Remember refusals too.** Otherwise a retry of a refused request could succeed later, after the client has been told that it failed.
- **Bound the memory, and be honest at the edge.** Once a response is forgotten, an old id is ambiguous. Refusing it is safe. Applying it might do it twice.
- **Check the payload.** The same id with a different amount is a bug in the client, and it's better to say so.

In a real service, the balance change and the remembered response must be saved in the **same transaction** or log record. A crash between them brings the duplicate back.

Orders work the same way: exchanges reject a repeated client order id, so resending after a timeout can't trade twice.
