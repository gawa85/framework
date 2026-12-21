#include "backend/fw_backend.h"

void fw_backend_destroy(FwBackend *backend)
{
    if (backend && backend->destroy) backend->destroy(backend);
}
