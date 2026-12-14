## Crawlspace

_Note: Crawlspace is still in heavy development and is presently unsuitable for deployment_

Crawlspace is a highly async game engine with a focus on low latency data
flow and networking-oriented state design. Its primary goal is to facilitate an
online game platform which facilitates UGC "worlds" emulating the style and
presentation of early net spaces, with a tight focus on liminality and light
horror aesthetics to carve a specific niche.

The engine's developer-side interface is Source-like with props and signals,
partially to ensure predictable and secure management of game execution state
to prevent replicating/executing malicious or unconstrained programs from UGC.

Local deployment is statically linked in and requires no "internal server" so
there's no risk of desync or needless socket latency when running locally. This
nominally allows for games to be pivoted/released by content developers as
standalone experiences if they no longer wish to publish content via.
the Crawlspace platform.
