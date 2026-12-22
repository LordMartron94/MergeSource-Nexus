# Keep Internet socket policy with callers

Nexus wraps Linux IPv4 and IPv6 TCP and UDP sockets in owned types to
confine native layouts, descriptor lifetimes and error conventions to one
backend. Callers choose blocking mode, endpoints, options and readiness
interests and retain responsibility for scheduling, framing and retries.
The backend follows [ADR 0004](./0004-process-spawn-communicate.md) for OS
errors and [ADR 0001](./0001-nexus-error-representation.md) for diagnostics.

## Consequences

- [Resolution](https://man7.org/linux/man-pages/man3/getaddrinfo.3.html)
  is explicit and synchronous. Numeric parsing avoids hidden DNS work.
  [Accept](https://man7.org/linux/man-pages/man2/accept.2.html) sets
  close-on-exec and blocking mode explicitly. [Close](https://man7.org/linux/man-pages/man2/close.2.html)
  consumes the handle even on error because Linux may reuse the descriptor.
- A pending or interrupted [connect](https://man7.org/linux/man-pages/man2/connect.2.html)
  needs readiness before checking `SO_ERROR`. Close failed TCP connections.
  Reusable [poll](https://man7.org/linux/man-pages/man2/poll.2.html) storage
  keeps waits allocation-free but scans linearly. Deadlines survive interruptions.
  Readiness reserves no data.
- [Sends](https://man7.org/linux/man-pages/man2/send.2.html) suppress SIGPIPE
  locally. Short transfers and would-block are ordinary outcomes.
  [Receives](https://man7.org/linux/man-pages/man2/recvmsg.2.html) distinguish
  TCP EOF from empty datagrams. Truncation consumes the datagram and reports
  its full length. Clients handle partial progress and synchronization.
