import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.const import CONF_ID

CODEOWNERS = ["@local"]
AUTO_LOAD = []

universal_remote_ns = cg.esphome_ns.namespace("universal_remote")
UniversalRemotePlugin = universal_remote_ns.class_("UniversalRemotePlugin", cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(UniversalRemotePlugin),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)