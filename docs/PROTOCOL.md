# Experimental MPF message format v1

This is an internal reference-model format, not a PCIe transaction, CXL packet, authenticated protocol or finalized hardware interface.

| Offset | Size (bytes) | Meaning |
| --- | --- | --- |
| 0 | 3 | ASCII `MPF` magic |
| 3 | 1 | Version = 1 |
| 4 | 1 | Source endpoint (0–15) |
| 5 | 1 | Destination endpoint (0–15, distinct from source) |
| 6 | 2 | Reserved, both zero |
| 8 | 8 | Unsigned tag, little endian |
| 16 | 8 | Unsigned payload, little endian |

Only exactly 24-byte frames with valid magic, version, reserved fields and endpoint identifiers are accepted. Runtime endpoint availability, configured bounds and authorization are enforced separately by the fabric. A decoded source is untrusted; an adapter must authenticate or bind the sender independently before forwarding. Tags are opaque correlation values, not unique sequence numbers or replay protection. No checksum, integrity tag, replay defense, transport framing, retransmission or encryption is provided. A real transport must supply those guarantees as applicable before deployment.
