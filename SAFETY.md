## Safety

**Note:** This document refers largely to CSAM as a stand in for illegal
material in a UGC context, as that is where the primary legal framework lies.
Similar policies, though often with less clear legal pathways, can be
exercised for NCII or apparent "snuff" content.

This policy is to be made available to all users and prospective users of
Crawlspace.

As a platform processing user personal data and UGC -- we have an obligation to
protect users' data and allow them to exercise their rights over that data,
protect users from illicit material, and report illegal material to the
appropriate authorities.

We will need to directly consult with the National Cyber Security Centre (NCSC)
to refine this plan moving forward.

Crawlspace UGC has two primary modes of storage/delivery:
- 1st-party account-wise world manifest uploads
- 3rd-party remotes hosting asset files

In the 1st-party case, we have a legal duty to prevent the upload/serving of
CSAM. In the 3rd-party case, whilst we are not necessarily _legally_
responsible since the 3rd-party host is the only one storing the information
where we are effectively a "write-through" client -- it is certainly a moral
responsibility to flag and report any illegal material that is exposed to
Crawlspace either incidentally or intentionally.

Additionally, for the time being we have no interest in allowing worlds to
contain adult imagery -- even if appropriately tagged. It is a complex topic
to moderate whether a given adult image/text/audio constitutes abuse, NCII or
other undesirable content, and can open the doorway to Crawlspace being used as
an exchange for such material.

At the end of the day for any automated scanning strategies we will always need
a report button and human reviewers for the edge cases -- automated strategies
we employ simply help alleviate load as our scale grows, and reduce the
likelihood of human error in this very important part of protecting the safety
of our players and community.

### Practical Stages

- Record signup IP+remote endpoint port in user table
- Log remote endpoint port on join server
- Add option for `EMERGENCY_HOLD` state on users to freeze access control
- Geolocate IPs to emit to an audit log for unhandled data privacy/safety
regions

- **Early/MVP Stages**

User content can be filtered through a CDN proxy which is accessed through
Cloudflare. Cloudflare can provide known-hash CSAM detection for any cachable
images; so as long as the backing proxy disallows images beyond our Cloudflare
caching tier, or requests which respond with a `private`/`no-store` header it
can provide part of the puzzle in concert with other Cloudflare features we'd
already want anyway. Cloudflare reports triggering back to us are just the
initiator for our own reporting system, but it provides "free" CSAM hash
scanning -- Cloudflare automated communications are issued via. webhook to the
backing server with the offending URL+hash; we'll need to key the URL back
into real data for some short, hot hold period.

For adult content in images/text we can run light local models on the
CDN/game servers -- [OpenNSFW2](https://github.com/bhky/opennsfw2) and
[Detoxify](https://github.com/unitaryai/detoxify) respectively. OpenNSFW does
not handle text-in-image so we would also need OCR->Detoxify.

For simplicity, audio will be restricted to included clips and possibly TTS,
and video embedding will be entirely omitted.

3D models will be deferred to purely reactive reporting to begin with. There
isn't really a standard way to analyze 3D models for inappropriate content
other than to just render it from a bunch of angles with different poses and
pass it back to image analysis. Implementing such a system can be an interim
post-launch goal.

User reports go into a weighted queue for staff to review. This will initially
probably be project members with split roles (game-masters, developers,
system administrators) that are given access to the queue -- scaling to the
point that report volume is unmanageable will be handled as it changes. Reports
will need to be handled both on an individual asset basis, and their containing
world alongside its author.

- **Mature Project**

Once we have a more robust footing -- both monetarily and in terms of getting a
grasp on our userbase -- the prime targets would be either
[Hive Moderation](https://hivemoderation.com/) (if we want to offload all
content identification/filtering) or [Thorn Safer](https://safer.io/solutions/)
(if we want to keep adult content identification to local models but offload to
a more comprehensive CSAM identification service). Hive Moderation would make
it far easier to integrate audio and video, and it can also pass through to
Thorn Safer for CSAM handling.

### Verification Laws

Whilst Crawlspace is not a social media platform, it does have social features.
Determining how it fits into Canadian/UK/... legal frameworks (i.e. would it
implicitly receive the same kind of exemptions as Roblox -- a platform with
much more sophisticated social features) would need to be cleared by a lawyer.

Nominally we would like to avoid KYC-like features, but if it is unavoidable
for legal reasons we will need to employ regional policy for it.

### Privacy & Data Protection

Whilst the core of Crawlspace is relatively "data hygienic" -- there are still
key operating procedure points to note.

Exercising the right to be forgotten is easy -- we have no need to retain any
user information by itself. The typical legal window is 30 days but unless a
user is flagged for serious breaches (see [CSAM](#csam)), we can just let them
immediately be deleted.

As long as all identifying information is scrubbed, we are allowed to keep the
internal user UUID as a skeleton/placeholder for the old account. This _cannot_
have any way to link back to a human being -- it can only be an orphaned,
anonymized identifier.

Any rolling backups of the core databases must be refreshed on a 30-day window
so that any account deletions naturally fall out of history in this time.

Server logs can be persisted for up to 60 days for legitimate interest
security and safety concerns -- we can have a rolling overwrite to keep this
continuous. In the event of a legal report/investigation -- the logs should be
quarantined for up to 1 year; the contained data is exempt from GDPR for that
period.

### CSAM

CSAM reporting obligations vary by jurisdiction. The following is a
non-exhaustive list of the protocols we would need to support. We don't
necessarily need to just reject connections from regions outside of this list,
but we could be walking on legal eggshells until any unhandled regions are
resolved. Given we will need to handle IP geolocation anyway, just add a
warning to the audit log if a connection comes in from an unhandled region.

#### Core Policy

The key strategies to take away from the following sections is:
- Proactively scan for CSAM in any uploaded or proxied UGC to the best of
our ability given current detection technologies.
- Keep the core server logs so that breaches can be provided with forensic
data to aid law enforcement. As-is logins provide a session `IP->UUID`
association, and most substantive user interaction produces logs. The only key
concern could be a disconnect between the CDN+proxy and the game server which
will need to be handled via. additional context tagging on the CDN+proxy to
relate to central identity. Additionally, a world's owner may not have
necessarily ever logged in in a session where illegal content from them was
proxied, so their signup IP must also be part of the user database. This is
of legitimate legal interest to retain as it is the only "necessary"
identifying information that a UGC author using entirely 3rd-party hosting may
have provided to Crawlspace. The remote endpoint port should be included for
NAT disambiguation.
- If an incident occurs -- the relevant server logs should be quarantined 1
year in a secure location. Logs should be tagged with their respective report
numbers and authorities (i.e. `ncmec_1234_inhope_5678_date.log`). Additionally,
any user or user-referenced tables should be extracted from the database and
stored in the same fashion. **This data must be secure, encrypted and
inaccessible to normal moderation/system administrator staff**. The user's
account in the live game should be flipped into an `EMERGENCY_HOLD` state which
prevents interaction with the account, and prevents other users from accessing
any of the account's content.
- In addition to the above, the specific incident data should include a
timestamp and the **exact** violating binary and its filename, hashes of all
relevant files, and a mapped breakdown of routing for the offending
transaction.
- Provide a portal and communication gateway for immediate takedown requests
to be processed and executed worldwide. General maximum turnaround is 24 hours.
- Geolocate any breaching origin IPs, and the initiating IP of the proxy, and
report the incident to:
	- The US NCMEC as the de-facto global authority.
     - Regional authorities where applicable.
     - The operating jurisdiction's authority where applicable. Current home
turf of Crawlspace is Ireland, so An Garda Síochána.

The quarantine storage access will be held exclusively by the project lead at
current operating scale. To protect in the event of serious injury or death,
the access key will be split using Shamir's Secret Sharing between a designated
successor, an attorney or executor, and a physical store (e.g. bank safety
deposit box). The specific configuration should require 2-of-3 to safeguard
against parallel failures -- i.e. the bank suffers a catastrophic destructive
event such as a fire, or the successor and their component are unavailable to
execute -- there is still a legally stringent avenue for retrieval.

**Note:** It is prudent that we communicate with An Garda Síochána to hand-off
quarantine data immediately on incidence -- providing sufficient technical
documentation such that the data can be managed independent of the context of
Crawlspace's infrastructure. This will need to be investigated in cooperation
with the Garda National Cyber Crime Bureau (GNCCB) and its specialized
Online Child Exploitation (OnCE) unit. We still need to keep the data ourselves
but this is a "last-ditch" safeguard against catastrophic infrastructural
and/or operational failure.

#### Regional Obligations

- **United Kingdom: Online Safety Act**

Services hold a statutory duty to proactively report detected, previously
unreported Child Sexual Exploitation and Abuse (CSEA) content. Reports must be
sent to the National Crime Agency (NCA) via. its dedicated Child Sexual
Exploitation & Abuse Industry Reporting Portal (CSEA-IRP).

- **European Union: Digital Services Act & "Chat Control"**

Under standard EU privacy law, platforms are generally restricted from scanning
interpersonal communications. There was a "temporary derogation" allowing
services to voluntarily scan for and report CSAM. This has been extended
until 2028.

EU privacy law requires that a platform respond to reports of illegal material
with immediate takedown. Handling here intersects with GDPR policy for
information requests, exercising "the right to be forgotten" etc.

If a platform becomes aware of information giving rise to a suspicion that a
serious criminal offence has occurred, or is likely to occur, they are mandated
to inform law enforcement authorities immediately.

Whilst there is currently no formal agency for handling such reports, the
US NCMEC acts as the de-facto global authority, and INHOPE acts as an
umbrella accessor for EU-wide regional authorities. Parallel reporting is
ideal.

Ahead of the 2028 cutoff, the EU is drafting a "Chat Control" protocol which
will assess risks and handoff cases to the as-of-yet nonexistent
"EU Centre on Child Sexual Abuse" to manage reports being forwarded to
Europol.

- **Australia: Online Safety Act**

Platforms must proactively take steps to "disrupt and deter" the creation and
distribution of CSAM. Companies face strict Basic Online Safety Expectations
and must submit regular, mandatory transparency reports detailing exactly how
effective their detection mechanisms are. Failure to comply can result in
massive financial penalties.

If an incident of CSAM or suspected CSAM is detected, it must be forwarded to
the "eSafety Commissioner".

- **Canada: Safe Social Media Act**

Social media platforms and AI chatbot services must proactively engineer their
systems to prevent child exploitation, completely block children from accessing
pornographic content, and restrict children under 16 from holding standard
social media accounts.

Platforms must constantly identify, assess, and mitigate systemic risks
inherent to their algorithms and features, submitting publicly transparent
"Digital Safety Plans."

Additionally, there is the Duty to Make Certain Content Inaccessible. For the
most critical categories of harm—specifically CSAM and non-consensual intimate
images (including sexualized AI deepfakes) -- regulated services must act
within 24 hours of a user report or detection to completely scrub and block
access to that content within Canada. Platforms are required to review and log
every report of harmful content within that strict window.

- **United States: ECPA & NCMEC Reporting Mandate**

Providers of electronic communication services or remote computing services are
legally required to report any facts or circumstances from which it is apparent
that a violation of federal CSAM laws has occurred or is occurring. Reports
must be sent directly to the National Center for Missing & Exploited Children
(NCMEC) via its CyberTipline.

While companies are not legally forced by this federal statute to proactively
scan for CSAM, if they happen to discover it -- whether through automated
screening tools like PhotoDNA or manual user reports—they are mandated to
report it. Failure to do so results in heavy civil fines. Under the ECPA,
reporting this material to NCMEC shields the provider from liability for
violating user privacy laws.

- **South Korea: Telecommunications Business Act**

Large online platforms, including gaming and social apps operating in the
country, are legally mandated to deploy proactive filtering technologies to
automatically detect and block illegal sexual material (including CSAM and
non-consensual deepfakes). Failing to implement these technical measures
results in severe corporate criminal liability. Reports should be issued to the
Korea Communications Standards Commission (KCSC).

- **Singapore: Online Safety Act**:

Singapore’s Infocomm Media Development Authority (IMDA) holds surgical
enforcement powers. If CSAM or grooming behavior is identified on your
platform, the government can issue an immediate Disabling Order or
Access Blocking Order. If a gaming platform fails to comply immediately, the
IMDA can fine the company or block the entire game from the Singaporean
internet.

- **Japan**

The Internet Hotline Center (IHC) acts as the central hub. While automated
scanning isn't explicitly forced by a single statute, Japanese internet service
providers and gaming platforms operate under strict, uniform industry codes of
conduct that mandate immediate removal upon notice.

- **Brazil: Marco Civil da Internet**

Platforms are generally not liable for user content until they receive a
specific court order to take it down. However, for CSAM and intimate imagery,
Brazilian judges are famous for using "nuclear options" -- if an international
tech platform or game fails to comply swiftly with a judicial order involving
child safety or illegal content, judges routinely issue country-wide bans on
the entire app or service. Reports are routed locally via SaferNet Brasil,
which coordinates directly with federal police.

- **Unhandled Regions**

In many developing nations, the local criminal code states that CSAM is
illegal, but there is no regulatory infrastructure for technology companies.
There are no national hotlines, and local police departments lack the
cyber-forensics units required to handle digital evidence or server logs.

We cannot always rely on local authorities to provide a portal. If a breach
occurs, local law enforcement may not have the tools to process technical data.
In these cases, we still make the default reports -- but we may need to work
more closely with law enforcement or seek legal consultation on a case-by-case
basis to ensure they are handled satisfactorily.
