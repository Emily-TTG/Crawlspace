## Plan

#### Application Model

Web-like. Worlds are static content hostable on any HTTP server. Crawlspace
server fetches the world descriptor and spawns a live multi-user instance from
it. Clients fetch assets directly from the host's webserver.

#### World Structure

- `world.json`: composition layer. Scene graph, transforms, entity instances,
- I/O wiring, inline primitive colliders, asset URL refs. Possibly add a binary
format later.
- glTF 2.0: meshes, materials, animations. Supports external URI refs,
VRM is built on it if we want to piggyback avatars.

Server fetches `world.json` (Possibly also fetches meshes needed for
mesh colliders). Clients fetch assets directly.

#### Doom/Quake/Source-style Entity I/O

Every entity has named outputs/events and inputs/commands.
`(my_output -> other.input, delay, fire_once)`.

- Geometry: `prop_static`, `prop_animated`
- Triggers: `trigger_volume`, `trigger_once`, `trigger_lookat`,
`prop_interactable`
- Logic: `logic_relay`, `logic_timer`, `logic_counter`, `logic_branch`,
`logic_random`, `logic_compute` (arithmetic/comparison multitool)
- Movement: `mover_linear`, `mover_rotating`, `mover_path`
- Player: `point_teleport`, `point_url`, `point_message`, `env_sound`,
`env_light`, `info_spawn`

#### Collision
- Primitives declared in `world.json`.
- Triangle meshes.

#### Resource Budget
Server policy -- server checks loaded world against configured limits at load
time. Same `world.json` portable across hosts with different limits.

#### Replicated Dynamic Bodies
- Bounded mass/size to prevent abuse.
- ~30Hz simulation tick, ~15-20Hz replication -- possibly client-authoritative 
replication rate or dynamic based on connection conditions.
- Sleeping bodies don't replicate.
- Hard cap on contact pairs per world.
- Use Jolt.

#### Distribution

- Closed source.
- Need to ship `THIRD_PARTY_NOTICES.txt` and/or embed in program for both
client and server.
- User self-hosting gets a server binary and the EULA.

#### Entitlements

**Only limit quantity, not quality.**
Every entity type and feature should be available on free tier;
paid tiers just get bigger budgets.

- Users' world limits can be increased by paying a membership fee
- Only author's tier affects world capability.
- Only official server can call out to billing/entitlement server.
- Control provider using server config file:
	- `static`: limits from config file only.
	- `ipc`: talks to local billing server process over ASIO `uds`.

```cpp
class entitlement_provider {
	virtual world_limits limits_for(const boost::uuids::uuid& owner) const = 0;
};

class static_entitlement_provider : public entitlement_provider { ... };
class ipc_entitlement_provider : public entitlement_provider { ... };
```

#### Billing

- Billing process lives on the same host as the main server, communicates via.
`boost::asio::local::stream_protocol`.
- Secondary `billing_protocol` "OTW" for IPC.
- Avoids handling billing service/main server up/down negotiation.
- No need for static domains or special handshakes/keys.
- Retry billing connection with backoff for ~10s, then refuse to start.
- Cache last-known limits per-owner UUID. Cached users keep working; uncached
complains if billing can't be reached.

#### World Instance Lifecycle

- Worlds are server-side instances with no persistent world state.
	- In future might let players have per-player limited persistent storage.
- Live instance spawns when either:
	- a client requests join for a `world.json` URL, or
	- an entity in another live world triggers a load/transfer.
- Instance torn down when last player leaves.
- First-joiner pays world.json fetch + asset/collider load + Jolt scene build.
Hopefully ~<1s to interactive.
- Decouple world spawn from connection -- something triggers an instance,
player connection is put in a "joining state" alongside any other new
clients, then all waiting are notified when the load is finished. While server
is populating they can be preloading visual assets.

#### One-Machine Scaling

Current one machine, single-threaded, one `io_context` model:
- One thread does TCP accept, UDP recv/send, libsodium AEAD verify on every
datagram, and (eventually) simulation ticks. SQLite auth/persistence on the
same thread.
- Network-bound @ ~150k UDP pkts/s before AEAD verify alone (~1us each)
eats a meaningful slice. Few hundred concurrent users before the io thread
saturates on packet I/O + crypto, before any sim cost.
- Simulation @ 30Hz Jolt with ~64 dynamic bodies, modest contact pairs,
~1-2ms/tick.
- One core would comfortably run up to ~10 busy worlds or a few dozen
near-idle.

One machine, multithreaded:
- 16-32 core box, ~100 idle worlds/core or ~5-10 busy worlds/core. ~10-25k
concurrent users across a few hundred to ~1k live instances is plausible before
needing a second machine.
- SQLite stops being fine somewhere in that range (write throughput, fsync,
no replication).

#### Distributed Scaling

- World URLs **are** an instance from a UX perspective -- if you visit a URL
you are visiting that place, alongside anyone else who happens to be there.
Basically the same problem as NAT tables.
- Keep TCP session cheap enough to re-establish against a different backend 
on failover.
- Per-world statistics for tick time, contact pairs, replication bytes,
players -- both for manual adjustment and automatic offload load balancing.
- If a world dies or needs to be sent elsewhere, at some point would be nice
if relocation could hand over player/dynamic entity states.
- If a server/world is at load capacity, players get put into a waitlist until
either space is freed up or the world can be transferred.

When such a pivot is made, the following centralized services need to be
considered:
- Billing-style server can be switched from IPC to remote calls pretty easily.
- Database moves to a Postgres server in lieu of SQLite for distributed -- keep
an eye on https://github.com/anarthal/nativepg

#### Security Concerns

- **Server is not authenticated to the client**

`begin_secure_session_request`/`response` is a raw `crypto_kx exchange` -- both
ends generate ephemeral keypairs and derive session keys. There's no server
long-term identity, no signature on the server's pubkey, no pinning. An active
MITM on the path completes the handshake with the client on one side and the
server on the other, sees plaintext both ways including the authorize packet's
password.

To fix -- server has a long-term Ed25519 keypair; signs its ephemeral kx pubkey
in begin_secure_session_response; client knows the server's Ed25519 pubkey
out-of-band (pinned in crawlspace://host URI fragment? shipped with the
official client? trust on first connect to a given host? your choice).

- **Sockets have no time/memory constraints**

A malformed or meddled request can cause the server-side session connection to
spin forever. Freeform fields have no capping and are all free to run up to
64KiB.

Smaller aspect but it would be worth allowing server-configurable per-IP
capping. Don't want to stop partners from playing together, do want to stop
30 clients coming from the same endpoint.

- **Lookup Timing Oracle**

`lookup_user_by_name` does the slow pwhash only in the case that the lookup
succeeds so a bad actor could do response-time probing for usernames.

Add a dummy password hash that occurs in failure pathways to equalize timing.

- **No Throttling**

Add per packet type throttling controls to avoid spam.

- **Server/Client Content Redirect**

Have the server compute a hash of all referred assets and send them to the
client so it can verify both are at least seeing the same data.

- **Malicious Content Logic**

World logic/triggers should have memory and compute limits so that oversights
in the allowed behavior can't cause a spin or eat up too much memory. Lives in
similar vein as normal world limits.

Content filtering for CDN fetches should only allow HTTP/HTTPS schemas, and
prevent fetches that resolve to dodgy DNS records -- `is_loopback()`, 
`is_link_local()`, `is_unspecified()`, `is_multicast()` or RFC1918
private-ranges.

- **User IP Exposure**

Content retrieval from web hosts can expose user IP -- no more threatening than
visiting any webpage, but it is important to mention and potentially raise to
users without spooking them. How to convey "exposes IP, but they're not
literally hosting the world and can't see chat messages etc." in a non-complex
way?

Possibly offer a web proxy depending on load conditions? That possibly exposes
a whole host of other issues -- needs to be authenticated as legitimate content
requests, potentially could lead to the server being blocked by services like
Cloudflare that could be gating a consumer-grade content server.
