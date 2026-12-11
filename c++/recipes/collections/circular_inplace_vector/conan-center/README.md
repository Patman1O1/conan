# Conan Center recipe for circular_inplace_vector

`recipes/circular_inplace_vector/` is a recipe laid out the way
[conan-center-index](https://github.com/conan-io/conan-center-index) expects.
Copy it into `recipes/` of your fork of conan-center-index and open a pull
request from there. This folder is not used when you build the project itself.

Before submitting:

1. Tag a release of circular_inplace_vector 0.2.0 and publish it.
2. In `all/conandata.yml`, set `url` to the release's source archive and
   `sha256` to its checksum.
3. In `all/conanfile.py`, set `homepage` and `topics`, check `license`
   matches your LICENSE file, and remove the TODO comments.
4. Test it locally from the conan-center-index checkout:
   `conan create recipes/circular_inplace_vector/all --version 0.2.0 --build=missing`

Conan Center only accepts projects that are past early development and used
beyond their author. See the
[inclusion criteria](https://github.com/conan-io/conan-center-index/blob/master/docs/adding_packages/inclusion_criteria_for_new_recipes.md).
