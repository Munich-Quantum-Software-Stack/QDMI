# QDMI {#mainpage}

<!-- IMPORTANT: Keep the line above as the first line and do not remove the label above. -->

## Quantum Device Management Interface

\snippet{doc} README.md DOXYGEN MAIN

## Choose a Starting Point

| Your goal                          | Guide                                                                                                                                                                                                           |
| ---------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Evaluate or adopt QDMI             | [Ecosystem and Community](ecosystem.md): deployments, integrations, publications, stewardship, and participation                                                                                                |
| Develop applications or middleware | The @ref client_interface, [architecture](rationale.md), and [MQT Core guides](https://mqt.readthedocs.io/projects/core/stable/qdmi/index.html) for drivers, C++/Python bindings, compilation, and SDK adapters |
| Connect hardware or services       | The @ref device_interface, [examples](examples.md), [device tutorial](tutorial.md), and [device template](templates.md)                                                                                         |
| Operate infrastructure             | @ref ecosystem-operations "Deployment responsibilities", provider configuration and authentication guides, and [MQT Core's Slurm integration](https://mqt.readthedocs.io/projects/core/stable/qdmi/slurm.html)  |

## From Interface to Execution

QDMI provides C11 headers for two interfaces: applications call the @ref
client_interface implemented by a driver; device libraries implement the @ref
device_interface called by that driver. Both cover sessions, queries, and jobs.
The [architecture and rationale](rationale.md) page explains compatibility,
stable device IDs, and handle ownership. The
[Using QDMI with CMake](installation.md) page covers the header package and
build helpers.

[Getting Started](getting_started.md) walks you through your first QDMI job. You
can run a circuit locally with MQT Core and DDSIM or build the example driver
and mock device from source.

For a larger example, follow the
[MQT Core execution tutorial](https://mqt.readthedocs.io/projects/core/stable/tutorials/qdmi_execution.html).
It shows how to discover a device, compile a circuit for it and check the
results. The
[compilation guide](https://mqt.readthedocs.io/projects/core/stable/compilation/index.html)
explains how MQT Core translates a circuit to the operations a target supports.
To connect to a provider, see the @ref ecosystem-implementations "available
device implementations".

## Versions and Further Reading

Use the version selector to choose documentation for your QDMI release. The
[installation guide](installation.md) explains selecting an interface version.
Match the documentation, driver, and device versions, and consult the
[upgrade guide](../UPGRADING.md) when moving between minor versions.

The @ref ecosystem-publications "publications" provide historical and
architectural context. The headers and documentation for your selected version
define its API. See the [FAQ](faq.md), [Support](support.md), and
[Contributing](contributing.md) for further questions and participation.
