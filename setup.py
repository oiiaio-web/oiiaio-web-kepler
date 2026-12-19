import sys

from setuptools import setup, Extension

if sys.platform == "win32":
    extra_compile_args = ["/std:c11", "/utf-8", "/O2"]
else:
    extra_compile_args = [
        "-std=c11",
        "-O2",
        "-finput-charset=UTF-8",
        "-fexec-charset=UTF-8",
    ]

# 1.6.1 起改为按 CPython 版本分别构建（cp38 / cp312 / cp314 / cp315 各自出一套）。
# 因此关闭 Limited API / abi3：abi3 一枚 wheel 就覆盖所有版本，无法"每版本一套"。
# Building per-interpreter wheels (cp38/cp312/cp314/cp315), so the stable ABI is disabled.
module = Extension(
    "oiiaio_web_kepler",
    sources=["oiiaio_web_kepler.c"],
    py_limited_api=False,
    extra_compile_args=extra_compile_args,
)

setup(
    name="oiiaio-web-kepler",
    version="1.6.1",
    description="轨道计算器 / 轨道力学计算器",
    long_description=open("README.md", encoding="utf-8-sig").read(),
    long_description_content_type="text/markdown",
    ext_modules=[module],
    install_requires=[],
    python_requires=">=3.8",
    url="https://github.com/oiiaio-web/oiiaio-web-kepler",
    project_urls={
        "Bug Reports": "https://github.com/oiiaio-web/oiiaio-web-kepler/issues",
        "Source": "https://github.com/oiiaio-web/oiiaio-web-kepler",
    },
    license="Apache 2.0",
    author="oiiaio-web",
    author_email="3926580760@qq.com",
    classifiers=[
        "License :: OSI Approved :: Apache Software License",
        "Programming Language :: Python :: 3",
        "Programming Language :: Python :: 3.8",
        "Programming Language :: Python :: 3.9",
        "Programming Language :: Python :: 3.10",
        "Programming Language :: Python :: 3.11",
        "Programming Language :: Python :: 3.12",
        "Programming Language :: Python :: 3.13",
        "Programming Language :: Python :: 3.14",
        "Programming Language :: Python :: 3.15",
        "Topic :: Scientific/Engineering :: Astronomy",
        "Topic :: Scientific/Engineering :: Physics",
    ],
    # 不再写 bdist_wheel.py_limited_api：wheel tag 由构建时的解释器决定（cp38-cp38 等）。
    # No py_limited_api option: the wheel tag follows the building interpreter.
)
