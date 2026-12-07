# VECTOR_CENTROID on MariaDB 13.2.1 RC

This experimental demonstration plugin accepts one VECTOR(3) column and returns a VECTOR(3) arithmetic mean. It ignores NULL inputs and returns NULL for empty input. It deliberately omits DISTINCT support and makes no production, cross-version ABI or window-performance claims.

Use headers and libmysqlservices from the exact server build. The following command was tested with the MariaDB 13.2.1 RC Linux x86-64 RPM development headers. Set SERVER_INCLUDE to its server include directory and MYSQL_SERVICES to the matching libmysqlservices.a.

Place the library in the plugin directory of a disposable 13.2.1 instance. Start it with `--plugin-maturity=experimental`. Run `SELECT VERSION()` and then `demo.sql`. The fixture loads and unloads the library, demonstrates NULL handling and stores the returned native vector with CREATE TABLE AS SELECT.

Observed with the matching MariaDB 13.2.1 embedded binary.

```text
centroid        [2,3,4]
empty_centroid  NULL
stored_centroid [2,3,4]
```

The stored column type was `vector(3)`. The [upstream aggregate-plugin walkthrough](https://mariadb.org/extending-mariadb-with-native-aggregate-plugins-laying-the-groundwork-for-hyperloglog/) explains the builder and aggregate lifecycle.
