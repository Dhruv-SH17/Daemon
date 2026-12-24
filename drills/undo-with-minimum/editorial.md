Store the running low beside each mark. Undoing a mark also undoes its effect on the low, because the entry below still holds the old one.

This works because a stack only changes at the top, so the marks below an entry can't change while it's there. A queue doesn't have that property, which is why a rolling minimum needs a monotonic queue instead.

To save memory, keep a second stack that only gets a value when it's lower than **or equal to** the current low. Leaving out "or equal" is the classic bug: two equal lows are then removed by one undo.
