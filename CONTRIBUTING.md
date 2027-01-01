# Contributing to QuranSource Adhan

Use the [development guide](docs/development.md) to build and test the packages you change. Add regression cases to the [shared fixtures](test-fixtures/README.md) when a change affects more than one language.

For a prayer time discrepancy, include the coordinates, local date, IANA time zone, calculation method, Asr convention, and overrides. Include the reference URL and the expected and actual instants.

Open a pull request explaining the change and listing the checks you ran. Update the package guide and [API reference](docs/api.md) if callers need to use the API differently. Maintainers can follow the [release guide](docs/releases.md) to draft a GitHub release from a version tag.

For repository-wide implementation boundaries and agent-oriented change routing, see [AGENTS.md](AGENTS.md) and the [agent workflow](docs/agent-workflows.md).
