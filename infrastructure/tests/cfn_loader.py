from pathlib import Path
import yaml


class CloudFormationLoader(yaml.SafeLoader):
    pass


def construct_intrinsic(loader, tag_suffix, node):
    if isinstance(node, yaml.ScalarNode):
        value = loader.construct_scalar(node)

    elif isinstance(node, yaml.SequenceNode):
        value = loader.construct_sequence(node)

    elif isinstance(node, yaml.MappingNode):
        value = loader.construct_mapping(node)

    else:
        raise ValueError(f"Unsupported YAML node: {node}")

    key = (
        "Ref"
        if tag_suffix == "Ref"
        else f"Fn::{tag_suffix}"
    )

    return {key: value}


CloudFormationLoader.add_multi_constructor(
    "!",
    construct_intrinsic
)


def load_template(path):
    with Path(path).open(encoding="utf-8") as file:
        return yaml.load(
            file,
            Loader=CloudFormationLoader
        )
