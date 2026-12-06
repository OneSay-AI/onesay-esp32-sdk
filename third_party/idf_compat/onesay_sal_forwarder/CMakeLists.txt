# OneSay build metadata only; no SAL implementation, headers, or source copies.
# A unique component basename avoids overriding the sole official SAL target.
idf_component_register(REQUIRES espressif__media_lib_sal)
