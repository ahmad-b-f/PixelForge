# Deployment plan

No hosts, URLs, deployment credentials or release scripts exist.

| Owner | Target | Release check |
| --- | --- | --- |
| Person 1 | Machine 1, Nginx over HTTPS | Publish reviewed static assets only. Check that private paths return no content. |
| Person 2 | Machine 2, C++ over HTTPS and WSS | Restrict browser origins, verify socket upgrades and retain binary files across restarts. |

Use separate public IP addresses. Keep data, backups and keys outside the static tree. The root Docker context excludes all files. Before using tier-specific contexts, define separate allowlists and inspect the resulting contents. Package only intended assets for CI and archives.

Release evidence will include authorized URLs, restart and rollback commands, a restore rehearsal and checks from campus Wi-Fi and mobile data. Two local containers cannot demonstrate the two-machine requirement.
